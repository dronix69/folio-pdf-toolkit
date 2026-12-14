#include "iconimage.h"

#include <QPainter>
#include <QUrlQuery>
#include <QSvgRenderer>

IconImageProvider::IconImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

QImage IconImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize) {
    QString path = id;
    QString color = QStringLiteral("#000000");
    if (const int query = path.indexOf(QLatin1Char('?')); query >= 0) {
        QUrlQuery parameters(path.mid(query + 1));
        const QString asked = parameters.queryItemValue(QStringLiteral("color"));
        if (!asked.isEmpty())
            color = asked;
        path = path.left(query);
    }

    const QString key = path + color;
    if (m_cache.contains(key)) {
        if (size)
            *size = m_cache.value(key).size();
        return m_cache.value(key);
    }

    // A crisp mask at twice the largest card icon, whatever the screen's
    // scale factor: the window itself is drawn at logical sizes.
    const int side = qMax(96, qMax(requestedSize.width(), requestedSize.height()));
    QImage image(side, side, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QSvgRenderer renderer(QStringLiteral(":/icons/") + path);
    if (renderer.isValid()) {
        QPainter drawing(&image);
        renderer.render(&drawing, QRectF(0, 0, side, side));
    }
    {
        QPainter tinting(&image);
        tinting.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tinting.fillRect(image.rect(), QColor(color));
    }

    if (size)
        *size = image.size();
    if (m_cache.size() > 256)
        m_cache.clear();
    m_cache.insert(key, image);
    return image;
}
