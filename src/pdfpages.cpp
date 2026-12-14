#include "pdfpages.h"

#include <QPdfDocument>
#include <QPainter>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>

PdfPages::PdfPages() : QQuickImageProvider(QQuickImageProvider::Image) {}

QImage PdfPages::requestImage(const QString &id, QSize *size, const QSize &requestedSize) {
    QString path = id;
    int page = 0;
    int width = 120;
    if (const int query = path.indexOf(QLatin1Char('?')); query >= 0) {
        const QUrlQuery parameters(path.mid(query + 1));
        page = parameters.queryItemValue(QStringLiteral("page")).toInt();
        width = parameters.queryItemValue(QStringLiteral("width")).toInt();
        path = path.left(query);
    }
    // QML percent-encodes the whole path, slashes included.
    path = QUrl::fromPercentEncoding(path.toUtf8());
    width = std::clamp(width, 32, 800);

    const QString key = path + QLatin1Char('#') + QString::number(page) + QLatin1Char('@')
                        + QString::number(width);
    if (m_cache.contains(key)) {
        if (size)
            *size = m_cache.value(key).size();
        return m_cache.value(key);
    }

    auto document = m_documents.value(path);
    if (!document) {
        document = QSharedPointer<QPdfDocument>::create();
        document->load(path);
        // A document that can't be read now may be readable later; only
        // working ones are kept.
        if (document->status() == QPdfDocument::Status::Ready)
            m_documents.insert(path, document);
    }
    if (document->status() != QPdfDocument::Status::Ready || page < 0
        || page >= document->pageCount()) {
        if (size)
            *size = QSize();
        return {};
    }

    const QSizeF points = document->pagePointSize(page);
    if (!points.isValid() || points.width() <= 0) {
        if (size)
            *size = QSize();
        return {};
    }

    // Twice the asked size, so the preview stays sharp on a scaled screen.
    const int pixelWidth = width * 2;
    const int pixelHeight = std::max(1, int(pixelWidth * points.height() / points.width()));
    QImage rendered = document->render(page, QSize(pixelWidth, pixelHeight));
    if (rendered.isNull()) {
        if (size)
            *size = QSize();
        return {};
    }

    // Qt PDF leaves the page's background transparent; on screen it would
    // show the window's dark surface through, so it is put on paper first.
    QImage image(rendered.size(), QImage::Format_RGB32);
    image.fill(Qt::white);
    {
        QPainter painter(&image);
        painter.drawImage(0, 0, rendered);
    }

    if (size)
        *size = image.size();
    if (m_cache.size() > 128)
        m_cache.clear();
    m_cache.insert(key, image);
    return image;
}
