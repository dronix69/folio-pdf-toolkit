#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantList>

// Folio's own translation format, read from the same files the plugin ships:
// i18n/<code>.json maps the English text to its translation. The codes are
// tried from the most general to the most specific (en, then "es" for
// "es-MX", then "es-MX"), exactly as Folio does, so one Spanish file covers
// every Spanish desktop.
class Catalog : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString language READ language CONSTANT)

public:
    explicit Catalog(const QString &directory = QStringLiteral(":/i18n"), QObject *parent = nullptr);

    QString language() const { return m_language; }

    Q_INVOKABLE QString t(const QString &english) const;
    // The same, with the values for %1, %2… filled in. QML strings are
    // JavaScript's, which have no arg().
    Q_INVOKABLE QString tf(const QString &english, const QVariantList &values) const;

    QString text(const QString &english) const { return t(english); }

    // Omarchy's language (`~/.config/omarchy/language`), or the desktop's
    // own, always as a code Folio knows (en, es, es-MX, pt-BR…).
    static QString systemLanguage();

private:
    void reload();

    QString m_directory;
    QString m_language;
    QHash<QString, QString> m_strings;
};
