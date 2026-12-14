#include "catalog.h"
#include "dependencies.h"
#include "items.h"
#include "theme.h"
#include "tools.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStandardPaths>
#include <QtTest>

class ToolkitTest : public QObject {
    Q_OBJECT

private slots:
    void cataloguesCoverTheSameTexts();
    void spanishFallsBackFromEsMx();
    void unknownTextIsItsOwnTranslation();
    void dependenciesAreProbed();
    void itemsAreStableAndOnlyOfferWhatWorks();
    void themeFallsBackWithoutAFile();
    void themeReadsOmarchysColours();

private:
    static QSet<QString> keys(const QString &file) {
        QFile handle(file);
        if (!handle.open(QIODevice::ReadOnly))
            return {};
        const QJsonObject object = QJsonDocument::fromJson(handle.readAll()).object();
        QSet<QString> set;
        for (auto it = object.begin(); it != object.end(); ++it)
            set.insert(it.key());
        return set;
    }

    static QString catalogue(const QString &language) {
        return QStringLiteral(SOURCE_DIR "/plugin/i18n/") + language + QStringLiteral(".json");
    }
};

void ToolkitTest::cataloguesCoverTheSameTexts() {
    const QSet<QString> english = keys(catalogue(QStringLiteral("en")));
    const QSet<QString> spanish = keys(catalogue(QStringLiteral("es")));
    QVERIFY(!english.isEmpty());
    // A text one file has and the other doesn't would show in English on a
    // Spanish desktop, or never at all.
    QCOMPARE(english - spanish, QSet<QString>());
    QCOMPARE(spanish - english, QSet<QString>());
}

void ToolkitTest::spanishFallsBackFromEsMx() {
    qputenv("PDF_TOOLKIT_LANGUAGE", "es-MX");
    const Catalog catalog(QStringLiteral(SOURCE_DIR "/plugin/i18n"));
    QCOMPARE(catalog.language(), QStringLiteral("es-MX"));
    // There is no es-MX.json: "es" is tried before English, as Folio does.
    QCOMPARE(catalog.t(QStringLiteral("Ready")), QStringLiteral("Listo"));
    QCOMPARE(catalog.tf(QStringLiteral("Needs %1"), {QStringLiteral("img2pdf")}),
             QStringLiteral("Requiere img2pdf"));
    qunsetenv("PDF_TOOLKIT_LANGUAGE");
}

void ToolkitTest::unknownTextIsItsOwnTranslation() {
    const Catalog catalog(QStringLiteral(SOURCE_DIR "/plugin/i18n"));
    QCOMPARE(catalog.t(QStringLiteral("Something nobody translated")),
             QStringLiteral("Something nobody translated"));
}

void ToolkitTest::dependenciesAreProbed() {
    const QVector<DependencyInfo> infos = probeDependencies();
    QCOMPARE(int(infos.size()), 3);
    QCOMPARE(infos.at(0).id, QStringLiteral("qpdf"));
    QCOMPARE(infos.at(1).id, QStringLiteral("ghostscript"));
    QCOMPARE(infos.at(2).id, QStringLiteral("img2pdf"));
    for (const DependencyInfo &info : infos) {
        QCOMPARE(info.available, !QStandardPaths::findExecutable(info.binary).isEmpty());
        QVERIFY(info.install.startsWith(QStringLiteral("sudo ")));
    }
}

void ToolkitTest::itemsAreStableAndOnlyOfferWhatWorks() {
    qputenv("PDF_TOOLKIT_LANGUAGE", "es-MX");
    const Catalog catalog(QStringLiteral(SOURCE_DIR "/plugin/i18n"));
    const QVector<DependencyInfo> infos = probeDependencies();
    const QJsonObject answer = pluginItems(catalog, infos);

    const QJsonArray items = answer.value(QStringLiteral("items")).toArray();
    QCOMPARE(int(items.size()), 5);
    QStringList ids;
    for (const QJsonValue &value : items) {
        const QJsonObject item = value.toObject();
        ids << item.value(QStringLiteral("id")).toString();
        QVERIFY(!item.value(QStringLiteral("name")).toString().isEmpty());
        QVERIFY(!item.value(QStringLiteral("subtitle")).toString().isEmpty());
        // A row of the menu's submenu is a target, not a place to navigate to.
        QVERIFY(!item.contains(QStringLiteral("open")));
    }
    QCOMPARE(ids, QStringList({QStringLiteral("merge"), QStringLiteral("split"),
                               QStringLiteral("compress"), QStringLiteral("extract"),
                               QStringLiteral("images")}));
    QCOMPARE(items.at(0).toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("Unir PDF"));

    // One action names the submenu; with something to run, it is offered.
    const QJsonArray actions = answer.value(QStringLiteral("actions")).toArray();
    QCOMPARE(actions.size(), 1);
    QCOMPARE(actions.first().toString(), QStringLiteral("toolkit"));
    qunsetenv("PDF_TOOLKIT_LANGUAGE");
}

void ToolkitTest::themeFallsBackWithoutAFile() {
    const Theme theme(QStringLiteral(SOURCE_DIR "/tests/no-theme-here"));
    QVERIFY(!theme.colors().isEmpty());
    QVERIFY(theme.colors().contains(QStringLiteral("background")));
    QVERIFY(theme.dark());
}

void ToolkitTest::themeReadsOmarchysColours() {
    bool dark = true;
    const QVariantMap colours = Theme::parse("mode = \"light\"\naccent = \"#89b4fa\"\n", &dark);
    QVERIFY(!dark);
    QCOMPARE(colours.value(QStringLiteral("accent")).toString(), QStringLiteral("#89b4fa"));
    QVERIFY(colours.contains(QStringLiteral("background")));
}

QTEST_GUILESS_MAIN(ToolkitTest)
#include "toolkit_tests.moc"
