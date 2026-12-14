#pragma once

#include <QObject>
#include <QVariantMap>

// Omarchy's palette, read from the same colors.toml Folio reads, and kept as
// hex strings so QML can use them as colours and in image URLs alike.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY changed)
    Q_PROPERTY(bool dark READ dark NOTIFY changed)

public:
    explicit Theme(const QString &directory = QString(), QObject *parent = nullptr);

    QVariantMap colors() const { return m_colors; }
    bool dark() const { return m_dark; }

    // What a colors.toml says, over the fallback palette: Omarchy themes
    // sometimes leave keys out.
    static QVariantMap parse(const QByteArray &text, bool *dark);

signals:
    void changed();

private:
    QVariantMap m_colors;
    bool m_dark = true;
};
