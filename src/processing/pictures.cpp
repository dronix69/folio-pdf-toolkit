#include "pictures.h"

#include <QImageReader>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>

#include <algorithm>

bool writePictures(const QStringList &pictures, const QString &output, const ImagePageOptions &options,
                   const std::function<void(int)> &progress, const std::atomic<bool> &stop, QString *error) {
    if (pictures.isEmpty()) {
        if (error)
            *error = QStringLiteral("There are no pictures to add.");
        return false;
    }

    QPdfWriter writer(output);
    writer.setResolution(72);  // one unit = one point, as the pages are computed
    writer.setTitle(QStringLiteral("Folio PDF Toolkit"));
    writer.setCreator(QStringLiteral("Folio PDF Toolkit"));

    QPainter painter;
    bool started = false;
    const double margin = options.marginMm * 72.0 / 25.4;

    for (qsizetype index = 0; index < pictures.size(); ++index) {
        if (stop)
            return false;

        QImageReader reader(pictures.at(index));
        reader.setAutoTransform(true);
        const QImage picture = reader.read();
        if (picture.isNull()) {
            if (error)
                *error = QStringLiteral("A picture couldn't be read.");
            if (started)
                painter.end();
            return false;
        }

        bool landscape = false;
        PageSize size = pageSizeFor(options, picture.size(), &landscape);
        // The picture's own size follows its pixels; there the margins would
        // only add white space, and img2pdf does the same.
        const double inset = size.fixed ? margin : 0;
        const double pageWidth = size.width;
        const double pageHeight = size.height;

        writer.setPageSize(QPageSize(QSizeF(pageWidth, pageHeight), QPageSize::Point,
                                     QStringLiteral("custom")));
        writer.setPageMargins(QMarginsF(0, 0, 0, 0), QPageLayout::Point);

        if (!started) {
            if (!painter.begin(&writer)) {
                if (error)
                    *error = QStringLiteral("The PDF couldn't be written.");
                return false;
            }
            started = true;
        } else if (index > 0) {
            writer.newPage();
        }

        const QRectF content(inset, inset, pageWidth - 2 * inset, pageHeight - 2 * inset);
        if (content.width() <= 0 || content.height() <= 0) {
            painter.end();
            if (error)
                *error = QStringLiteral("The margins leave no room for the picture.");
            return false;
        }

        QRectF target = content;
        if (options.fit != QLatin1String("stretch")) {
            const double scale = std::min(content.width() / picture.width(),
                                          content.height() / picture.height());
            const QSizeF scaled(picture.width() * scale, picture.height() * scale);
            target = QRectF(content.center().x() - scaled.width() / 2,
                            content.center().y() - scaled.height() / 2,
                            scaled.width(), scaled.height());
        }
        painter.drawImage(target, picture);
        progress(int((index + 1) * 100 / pictures.size()));
    }

    if (!started) {
        if (error)
            *error = QStringLiteral("The PDF couldn't be written.");
        return false;
    }
    painter.end();
    return true;
}
