#pragma once

#include <QHash>
#include <QImage>
#include <QQuickImageProvider>

// Draws the plugin's SVGs in a colour from the theme, the way Folio colours
// the glyphs it draws itself: the picture's shape is used as a mask.
class IconImageProvider : public QQuickImageProvider {
public:
    IconImageProvider();

    // "merge.svg?color=%23c8c8d0"
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    QHash<QString, QImage> m_cache;
};
