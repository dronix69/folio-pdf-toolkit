#include "catalog.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>

Catalog::Catalog(const QString &directory, QObject *parent)
    : QObject(parent), m_directory(directory), m_language(systemLanguage()) {
    reload();
}

QString Catalog::systemLanguage() {
    // Tests and unusual setups can name the language outright; Folio does,
    // for the commands it runs, in the language it is showing.
    QString code = QString::fromUtf8(qgetenv("PDF_TOOLKIT_LANGUAGE")).trimmed();
    if (code.isEmpty())
        code = QString::fromUtf8(qgetenv("FOLIO_LANGUAGE")).trimmed();
    if (code.isEmpty()) {
        QFile file(QDir::homePath() + QStringLiteral("/.config/omarchy/language"));
        if (file.open(QIODevice::ReadOnly))
            code = QString::fromUtf8(file.readLine()).trimmed();
    }
    if (code.isEmpty()) {
        code = QLocale::system().name();
        code.replace(QLatin1Char('_'), QLatin1Char('-'));
    }
    static const QRegularExpression valid(QStringLiteral("^[a-z]{2,3}(-[A-Za-z]{2})?$"));
    return valid.match(code).hasMatch() ? code : QStringLiteral("en");
}

void Catalog::reload() {
    m_strings.clear();
    QStringList codes{QStringLiteral("en"), m_language.section(QLatin1Char('-'), 0, 0), m_language};
    codes.removeDuplicates();
    for (const QString &code : std::as_const(codes)) {
        QFile file(m_directory + QLatin1Char('/') + code + QStringLiteral(".json"));
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
        for (auto it = object.begin(); it != object.end(); ++it)
            if (it.value().isString() && !it.value().toString().isEmpty())
                m_strings.insert(it.key(), it.value().toString());
    }
}

QString Catalog::t(const QString &english) const {
    return m_strings.value(english, english);
}

QString Catalog::tf(const QString &english, const QVariantList &values) const {
    QString text = t(english);
    for (qsizetype i = 0; i < values.size(); ++i)
        text.replace(QStringLiteral("%%1").arg(i + 1), values.at(i).toString());
    return text;
}
