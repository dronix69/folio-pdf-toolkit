#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QRegularExpression>

namespace {

// Omarchy's fallback palette, as Folio uses when there is no theme to read.
QVariantMap fallbackColors() {
    return {
        {QStringLiteral("accent"), QStringLiteral("#ffd60a")},
        {QStringLiteral("background"), QStringLiteral("#16161a")},
        {QStringLiteral("dark_background"), QStringLiteral("#111114")},
        {QStringLiteral("darker_background"), QStringLiteral("#0d0d10")},
        {QStringLiteral("lighter_background"), QStringLiteral("#232329")},
        {QStringLiteral("selection"), QStringLiteral("#2c2c34")},
        {QStringLiteral("foreground"), QStringLiteral("#c8c8d0")},
        {QStringLiteral("bright_foreground"), QStringLiteral("#ececf1")},
        {QStringLiteral("muted"), QStringLiteral("#8a8a96")},
        {QStringLiteral("red"), QStringLiteral("#f7768e")},
        {QStringLiteral("yellow"), QStringLiteral("#e0af68")},
        {QStringLiteral("blue"), QStringLiteral("#7aa2f7")},
        {QStringLiteral("magenta"), QStringLiteral("#bb9af7")},
        {QStringLiteral("cyan"), QStringLiteral("#7dcfff")},
        {QStringLiteral("orange"), QStringLiteral("#ff9e64")},
    };
}

}  // namespace

QVariantMap Theme::parse(const QByteArray &text, bool *dark) {
    QVariantMap colors = fallbackColors();
    const QString contents = QString::fromUtf8(text);
    static const QRegularExpression colorLine(
        QStringLiteral(R"re(^\s*([a-z_]+)\s*=\s*["'](#[0-9a-fA-F]{6})["'])re"),
        QRegularExpression::MultilineOption);
    for (auto it = colorLine.globalMatch(contents); it.hasNext();) {
        const auto match = it.next();
        const QColor color(match.captured(2));
        if (color.isValid())
            colors.insert(match.captured(1), color.name());
    }
    if (dark) {
        static const QRegularExpression lightLine(
            QStringLiteral(R"re(^\s*mode\s*=\s*["']light["'])re"),
            QRegularExpression::MultilineOption);
        *dark = !lightLine.match(contents).hasMatch();
    }
    return colors;
}

Theme::Theme(const QString &directory, QObject *parent)
    : QObject(parent),
      m_colors(fallbackColors()) {
    const QString current = directory.isEmpty()
                                ? QDir::homePath() + QStringLiteral("/.local/state/omarchy/current")
                                : directory;
    QFile file(current + QStringLiteral("/theme/colors.toml"));
    if (file.open(QIODevice::ReadOnly))
        m_colors = parse(file.readAll(), &m_dark);

    // The text drawn on the accent, black or white by its luminance, as
    // Folio picks it, so a light accent never gets white text.
    const QColor accent(m_colors.value(QStringLiteral("accent")).toString());
    if (accent.isValid()) {
        const double luminance = 0.299 * accent.redF() + 0.587 * accent.greenF()
                                 + 0.114 * accent.blueF();
        m_colors.insert(QStringLiteral("accent_foreground"),
                        luminance > 0.55 ? QStringLiteral("#000000") : QStringLiteral("#ffffff"));
    } else {
        m_colors.insert(QStringLiteral("accent_foreground"), QStringLiteral("#000000"));
    }
}
