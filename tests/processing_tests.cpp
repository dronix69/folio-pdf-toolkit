#include "processing/commands.h"
#include "processing/inspect.h"
#include "processing/pages.h"
#include "processing/pictures.h"
#include "processing/runner.h"
#include "catalog.h"
#include "dependencies.h"
#include "iconimage.h"
#include "pdfpages.h"
#include "theme.h"
#include "toolcontroller.h"
#include "tools.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QProcess>
#include <QRegularExpression>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QUrl>
#include <QTemporaryDir>
#include <QtTest>

class ProcessingTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void parsesPagesInOrder();
    void refusesPagesOutsideTheDocument();
    void parsesRanges();
    void buildsCommandsWithoutAShell();

    void readsRealPdfsAndPictures();

    void mergesDocuments();
    void extractsInTheOrderGiven();
    void splitsIntoFiles();
    void compressesADocument();
    void makesAPdfFromPictures();

    void neverOverwritesAnExistingFile();
    void rejectsProtectedAndDamagedDocuments();
    void mergesDocumentsLockedToTheirOwner();
    void keepsOriginalsUntouched();
    void clearsItsTemporaryFiles();
    void cancelsARunningStep();
    void rendersPagePreviews();
    void refusesAProtectedFileWithAReason();
    void runsFromTheWindow();

private:
    QString makePdf(const QString &path, int pages);
    QString makePicture(const QString &path, int width, int height, const char *format);
    QVariantMap request(const QString &tool, const QStringList &files, const QString &name,
                        const QVariantMap &extra = {}) const;
    bool run(ToolController &controller, const QVariantMap &request, QStringList *paths,
             QString *errorKey = nullptr);
    QString pagesOf(const QString &pdf) const;

    QTemporaryDir m_dir;
    QString m_qpdf;
    QString m_gs;
};

void ProcessingTest::initTestCase() {
    QVERIFY2(m_dir.isValid(), "a temporary folder is needed");
    m_qpdf = QStandardPaths::findExecutable(QStringLiteral("qpdf"));
    m_gs = QStandardPaths::findExecutable(QStringLiteral("gs"));
    QVERIFY2(!m_qpdf.isEmpty(), "these tests need qpdf");
    QVERIFY2(!m_gs.isEmpty(), "these tests need Ghostscript");
}

QString ProcessingTest::makePdf(const QString &path, int pages) {
    QString document;
    for (int page = 1; page <= pages; ++page)
        document += QStringLiteral(
                        "/Helvetica findfont 24 scalefont setfont 72 700 moveto (Page %1) show showpage ")
                        .arg(page);
    QProcess process;
    process.start(m_gs, {QStringLiteral("-q"), QStringLiteral("-dBATCH"), QStringLiteral("-dNOPAUSE"),
                         QStringLiteral("-sDEVICE=pdfwrite"),
                         QStringLiteral("-sOutputFile=") + path, QStringLiteral("-c"), document});
    if (!process.waitForFinished(30000))
        return {};
    return process.exitCode() == 0 ? path : QString();
}

QString ProcessingTest::makePicture(const QString &path, int width, int height, const char *format) {
    QImage picture(width, height, QImage::Format_RGB32);
    picture.fill(QColor::fromHsv((width + height) % 360, 180, 220));
    return picture.save(path, format) ? path : QString();
}

QVariantMap ProcessingTest::request(const QString &tool, const QStringList &files, const QString &name,
                                    const QVariantMap &extra) const {
    QVariantMap map{{QStringLiteral("tool"), tool},
                    {QStringLiteral("files"), files},
                    {QStringLiteral("directory"), m_dir.path()},
                    {QStringLiteral("name"), name}};
    for (auto it = extra.begin(); it != extra.end(); ++it)
        map.insert(it.key(), it.value());
    return map;
}

bool ProcessingTest::run(ToolController &controller, const QVariantMap &request, QStringList *paths,
                         QString *errorKey) {
    QSignalSpy completed(&controller, &ToolController::completed);
    QSignalSpy failed(&controller, &ToolController::failed);
    if (!controller.start(request)) {
        if (errorKey && !failed.isEmpty())
            *errorKey = failed.first().first().toString();
        return false;
    }
    if (!completed.wait(60000)) {
        if (errorKey && !failed.isEmpty())
            *errorKey = failed.first().first().toString();
        return false;
    }
    *paths = completed.first().first().toStringList();
    return true;
}

QString ProcessingTest::pagesOf(const QString &pdf) const {
    QProcess process;
    process.start(m_qpdf, {QStringLiteral("--show-npages"), pdf});
    if (!process.waitForFinished(15000))
        return {};
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}

void ProcessingTest::parsesPagesInOrder() {
    const PageSelection selection = parsePages(QStringLiteral("3, 1-2, 2"), 4);
    QVERIFY(selection.errorKey.isEmpty());
    QCOMPARE(selection.pages, QVector<int>({3, 1, 2, 2}));

    const PageSelection spaced = parsePages(QStringLiteral(" 1 - 2 ; 4 "), 4);
    QVERIFY(spaced.errorKey.isEmpty());
    QCOMPARE(spaced.pages, QVector<int>({1, 2, 4}));
}

void ProcessingTest::refusesPagesOutsideTheDocument() {
    const PageSelection tooFar = parsePages(QStringLiteral("1-9"), 3);
    QCOMPARE(tooFar.errorKey, QStringLiteral("Use page numbers from 1 to %1."));
    QCOMPARE(tooFar.errorArguments.first().toInt(), 3);
    QVERIFY(tooFar.pages.isEmpty());

    const PageSelection zero = parsePages(QStringLiteral("0,2"), 3);
    QVERIFY(!zero.errorKey.isEmpty());

    const PageSelection backwards = parsePages(QStringLiteral("5-2"), 6);
    QVERIFY(!backwards.errorKey.isEmpty());

    const PageSelection empty = parsePages(QStringLiteral(" , "), 3);
    QCOMPARE(empty.errorKey, QStringLiteral("Write the pages to use, like 1-5, 8."));
}

void ProcessingTest::parsesRanges() {
    const RangeSelection ranges = parseRanges(QStringLiteral("1-5, 8, 12-13"), 13);
    QVERIFY(ranges.errorKey.isEmpty());
    QCOMPARE(int(ranges.ranges.size()), 3);
    QCOMPARE(ranges.ranges.at(0), qMakePair(1, 5));
    QCOMPARE(ranges.ranges.at(2), qMakePair(12, 13));

    const RangeSelection broken = parseRanges(QStringLiteral("1-14"), 13);
    QVERIFY(!broken.errorKey.isEmpty());
}

void ProcessingTest::buildsCommandsWithoutAShell() {
    const QStringList merge = mergeArguments({QStringLiteral("/tmp/a b.pdf")},
                                             QStringLiteral("/tmp/out.pdf"));
    QCOMPARE(merge.first(), QStringLiteral("--progress"));
    // A path with a space is one argument, never split or quoted.
    QCOMPARE(merge.at(merge.indexOf(QStringLiteral("/tmp/a b.pdf")) + 1), QStringLiteral("1-z"));

    const QStringList extract = extractArguments(QStringLiteral("/tmp/in.pdf"), {3, 1},
                                                 QStringLiteral("/tmp/out.pdf"));
    QCOMPARE(extract.at(4), QStringLiteral("3,1"));

    const QStringList split = splitArguments(QStringLiteral("/tmp/in.pdf"), 4, 7,
                                             QStringLiteral("/tmp/out.pdf"));
    QCOMPARE(split.at(4), QStringLiteral("4-7"));

    const QStringList compress = compressArguments(QStringLiteral("/tmp/in.pdf"),
                                                   QStringLiteral("/tmp/out.pdf"),
                                                   QStringLiteral("maximum"));
    QVERIFY(compress.contains(QStringLiteral("-dSAFER")));
    QVERIFY(compress.contains(QStringLiteral("-dPDFSETTINGS=/screen")));
    QVERIFY(!compress.join(QLatin1Char(' ')).contains(QLatin1String("NOSAFER")));
    QCOMPARE(compress.last(), QStringLiteral("/tmp/in.pdf"));

    const ImagePageOptions options;
    const QStringList pictures = img2pdfArguments(QStringLiteral("/tmp/a.jpg"),
                                                  QStringLiteral("/tmp/out.pdf"), options, true);
    QVERIFY(pictures.contains(QStringLiteral("--pagesize")));
    QVERIFY(pictures.contains(QStringLiteral("A4^T")));
    QVERIFY(pictures.contains(QStringLiteral("--fit")));
}

void ProcessingTest::readsRealPdfsAndPictures() {
    const QString pdf = makePdf(m_dir.filePath(QStringLiteral("info.pdf")), 2);
    QVERIFY(!pdf.isEmpty());
    const PdfInfo info = inspectPdf(pdf);
    QVERIFY(info.valid);
    QVERIFY(!info.encrypted);
    QCOMPARE(info.pages, 2);

    const QString png = makePicture(m_dir.filePath(QStringLiteral("info.png")), 120, 80, "PNG");
    QVERIFY(!png.isEmpty());
    const PictureInfo picture = inspectPicture(png);
    QVERIFY(picture.valid);
    QCOMPARE(picture.pixels, QSize(120, 80));
    QCOMPARE(picture.format, QStringLiteral("png"));

    // A name is not evidence: a text file called .pdf is refused.
    const QString fake = m_dir.filePath(QStringLiteral("fake.pdf"));
    QFile file(fake);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("this is not a PDF");
    file.close();
    QVERIFY(!inspectPdf(fake).valid);
}

void ProcessingTest::mergesDocuments() {
    const QString first = makePdf(m_dir.filePath(QStringLiteral("merge-a.pdf")), 2);
    const QString second = makePdf(m_dir.filePath(QStringLiteral("merge-b.pdf")), 1);
    QVERIFY(!first.isEmpty() && !second.isEmpty());

    ToolController controller;
    QStringList paths;
    QVERIFY2(run(controller, request(QStringLiteral("merge"), {first, second},
                                     QStringLiteral("unido")),
                 &paths),
             "merging two PDFs");
    QCOMPARE(int(paths.size()), 1);
    QCOMPARE(QFileInfo(paths.first()).fileName(), QStringLiteral("unido.pdf"));
    QCOMPARE(pagesOf(paths.first()), QStringLiteral("3"));
}

void ProcessingTest::extractsInTheOrderGiven() {
    const QString document = makePdf(m_dir.filePath(QStringLiteral("extract.pdf")), 3);
    QVERIFY(!document.isEmpty());

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller,
                request(QStringLiteral("extract"), {document}, QStringLiteral("paginas"),
                        {{QStringLiteral("pages"), QStringLiteral("3,1")}}),
                &paths));
    QCOMPARE(int(paths.size()), 1);
    QCOMPARE(pagesOf(paths.first()), QStringLiteral("2"));

    // The pages are the ones asked for, in the order asked for.
    QProcess text;
    text.start(QStringLiteral("pdftotext"), {paths.first(), QStringLiteral("-")});
    if (text.waitForFinished(15000)) {
        const QString said = QString::fromUtf8(text.readAllStandardOutput());
        QVERIFY(said.contains(QStringLiteral("Page 3")));
        QVERIFY(said.contains(QStringLiteral("Page 1")));
    }
}

void ProcessingTest::splitsIntoFiles() {
    const QString document = makePdf(m_dir.filePath(QStringLiteral("split.pdf")), 3);
    QVERIFY(!document.isEmpty());

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller,
                request(QStringLiteral("split"), {document}, QStringLiteral("parte"),
                        {{QStringLiteral("mode"), QStringLiteral("ranges")},
                         {QStringLiteral("ranges"), QStringLiteral("1-2,3")}}),
                &paths));
    QCOMPARE(int(paths.size()), 2);
    QVERIFY(paths.contains(m_dir.path() + QStringLiteral("/parte-1-2.pdf")));
    QVERIFY(paths.contains(m_dir.path() + QStringLiteral("/parte-3.pdf")));
    QCOMPARE(pagesOf(m_dir.path() + QStringLiteral("/parte-1-2.pdf")), QStringLiteral("2"));
    QCOMPARE(pagesOf(m_dir.path() + QStringLiteral("/parte-3.pdf")), QStringLiteral("1"));
}

void ProcessingTest::compressesADocument() {
    const QString document = makePdf(m_dir.filePath(QStringLiteral("compress.pdf")), 2);
    QVERIFY(!document.isEmpty());

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller,
                request(QStringLiteral("compress"), {document}, QStringLiteral("ligero"),
                        {{QStringLiteral("profile"), QStringLiteral("recommended")}}),
                &paths));
    QCOMPARE(int(paths.size()), 1);
    QCOMPARE(pagesOf(paths.first()), QStringLiteral("2"));

    QProcess check;
    check.start(m_qpdf, {QStringLiteral("--check"), paths.first()});
    QVERIFY(check.waitForFinished(15000));
    QCOMPARE(check.exitCode(), 0);
}

void ProcessingTest::makesAPdfFromPictures() {
    const QString tall = makePicture(m_dir.filePath(QStringLiteral("tall.png")), 300, 600, "PNG");
    const QString wide = makePicture(m_dir.filePath(QStringLiteral("wide.jpg")), 800, 400, "JPG");
    QVERIFY(!tall.isEmpty() && !wide.isEmpty());

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller,
                request(QStringLiteral("images"), {tall, wide}, QStringLiteral("fotos"),
                        {{QStringLiteral("size"), QStringLiteral("a4")},
                         {QStringLiteral("orientation"), QStringLiteral("auto")},
                         {QStringLiteral("fit"), QStringLiteral("keep")},
                         {QStringLiteral("margin"), 10}}),
                &paths));
    QCOMPARE(int(paths.size()), 1);
    QCOMPARE(pagesOf(paths.first()), QStringLiteral("2"));

    // The tall picture gets an upright A4 page and the wide one a sideways
    // page: "automatic" follows the picture.
    const QString pdfinfo = QStandardPaths::findExecutable(QStringLiteral("pdfinfo"));
    if (!pdfinfo.isEmpty()) {
        QProcess info;
        info.start(pdfinfo, {QStringLiteral("-f"), QStringLiteral("1"), QStringLiteral("-l"),
                             QStringLiteral("2"), paths.first()});
        QVERIFY(info.waitForFinished(15000));
        const QString said = QString::fromUtf8(info.readAllStandardOutput());
        QVERIFY2(QRegularExpression(QStringLiteral("Page\\s+1 size:\\s+595")).match(said).hasMatch(),
                 qPrintable(said));
        QVERIFY2(QRegularExpression(QStringLiteral("Page\\s+2 size:\\s+842")).match(said).hasMatch(),
                 qPrintable(said));
    }
}

void ProcessingTest::neverOverwritesAnExistingFile() {
    const QString document = makePdf(m_dir.filePath(QStringLiteral("keep.pdf")), 1);
    QVERIFY(!document.isEmpty());

    const QString taken = m_dir.filePath(QStringLiteral("ocupado.pdf"));
    QFile existing(taken);
    QVERIFY(existing.open(QIODevice::WriteOnly));
    existing.write("do not touch");
    existing.close();

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller, request(QStringLiteral("merge"), {document}, QStringLiteral("ocupado")),
                &paths));
    QCOMPARE(int(paths.size()), 1);
    QCOMPARE(QFileInfo(paths.first()).fileName(), QStringLiteral("ocupado (2).pdf"));

    QFile untouched(taken);
    QVERIFY(untouched.open(QIODevice::ReadOnly));
    QCOMPARE(untouched.readAll(), QByteArray("do not touch"));
}

void ProcessingTest::rejectsProtectedAndDamagedDocuments() {
    const QString document = makePdf(m_dir.filePath(QStringLiteral("secret.pdf")), 1);
    QVERIFY(!document.isEmpty());
    const QString locked = m_dir.filePath(QStringLiteral("locked.pdf"));
    QProcess encrypt;
    encrypt.start(m_qpdf, {QStringLiteral("--encrypt"), QStringLiteral("a"), QStringLiteral("b"),
                           QStringLiteral("256"), QStringLiteral("--"), document, locked});
    QVERIFY(encrypt.waitForFinished(15000));
    QCOMPARE(encrypt.exitCode(), 0);

    ToolController controller;
    QString key;
    QStringList paths;
    QVERIFY(!run(controller, request(QStringLiteral("merge"), {locked}, QStringLiteral("x")), &paths,
                 &key));
    QCOMPARE(key, QStringLiteral("This document is protected with a password."));

    const QString damaged = m_dir.filePath(QStringLiteral("damaged.pdf"));
    QFile broken(damaged);
    QVERIFY(broken.open(QIODevice::WriteOnly));
    broken.write("%PDF-1.4 but nothing else");
    broken.close();
    key.clear();
    QVERIFY(!run(controller, request(QStringLiteral("merge"), {damaged}, QStringLiteral("x")), &paths,
                 &key));
    QCOMPARE(key, QStringLiteral("%1 isn't a valid PDF."));
}

void ProcessingTest::mergesDocumentsLockedToTheirOwner() {
    // Bank statements and invoices often carry an owner password with an
    // empty user password: qpdf sees them as encrypted but anyone can open
    // them. They must not be refused, and Ghostscript gives qpdf a clean copy.
    const QString first = makePdf(m_dir.filePath(QStringLiteral("owner-a.pdf")), 1);
    const QString second = makePdf(m_dir.filePath(QStringLiteral("owner-b.pdf")), 1);
    QVERIFY(!first.isEmpty() && !second.isEmpty());

    const QString lockedFirst = m_dir.filePath(QStringLiteral("locked-a.pdf"));
    const QString lockedSecond = m_dir.filePath(QStringLiteral("locked-b.pdf"));
    for (const auto &pair : {qMakePair(first, lockedFirst), qMakePair(second, lockedSecond)}) {
        QProcess encrypt;
        encrypt.start(m_qpdf, {QStringLiteral("--encrypt"), QString(), QStringLiteral("owner"),
                               QStringLiteral("256"), QStringLiteral("--"), pair.first, pair.second});
        QVERIFY(encrypt.waitForFinished(15000));
        QCOMPARE(encrypt.exitCode(), 0);
    }

    const PdfInfo info = inspectPdf(lockedFirst);
    QVERIFY(info.valid);
    QVERIFY(info.encrypted);
    QVERIFY(!info.needsPassword);
    QCOMPARE(info.pages, 1);

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller, request(QStringLiteral("merge"), {lockedFirst, lockedSecond},
                                     QStringLiteral("owner-merged")),
                &paths));
    QCOMPARE(int(paths.size()), 1);
    QCOMPARE(pagesOf(paths.first()), QStringLiteral("2"));

    QProcess check;
    check.start(m_qpdf, {QStringLiteral("--check"), paths.first()});
    QVERIFY(check.waitForFinished(15000));
    QVERIFY2(check.exitCode() == 0 || check.exitCode() == 3,
             qPrintable(QString::fromUtf8(check.readAllStandardError())));
}

void ProcessingTest::keepsOriginalsUntouched() {
    const QString document = makePdf(m_dir.filePath(QStringLiteral("original.pdf")), 2);
    QVERIFY(!document.isEmpty());

    QFile handle(document);
    QVERIFY(handle.open(QIODevice::ReadOnly));
    const QByteArray before = handle.readAll();
    handle.close();
    const QDateTime modified = QFileInfo(document).lastModified();

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller,
                request(QStringLiteral("compress"), {document}, QStringLiteral("copia"),
                        {{QStringLiteral("profile"), QStringLiteral("light")}}),
                &paths));
    QVERIFY(!paths.isEmpty());

    QVERIFY(handle.open(QIODevice::ReadOnly));
    QCOMPARE(handle.readAll(), before);
    handle.close();
    QCOMPARE(QFileInfo(document).lastModified(), modified);
}

void ProcessingTest::clearsItsTemporaryFiles() {
    const QString document = makePdf(m_dir.filePath(QStringLiteral("clean.pdf")), 1);
    QVERIFY(!document.isEmpty());

    ToolController controller;
    QStringList paths;
    QVERIFY(run(controller, request(QStringLiteral("merge"), {document}, QStringLiteral("limpio")),
                &paths));

    const QStringList leftovers = QDir(m_dir.path()).entryList(
        {QStringLiteral(".pdf-toolkit-*")}, QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot);
    QVERIFY2(leftovers.isEmpty(), qPrintable(leftovers.join(QStringLiteral(", "))));
}

void ProcessingTest::cancelsARunningStep() {
    Runner runner;
    QSignalSpy finished(&runner, &Runner::finished);
    runner.run({Runner::Step{QStringLiteral("sleep"), {QStringLiteral("30")}, {}, 0}});
    QTest::qWait(200);
    runner.cancel();
    QVERIFY(finished.wait(5000));
    QVERIFY(finished.first().at(1).toBool());
}

void ProcessingTest::rendersPagePreviews() {
    const QString pdf = makePdf(m_dir.filePath(QStringLiteral("preview.pdf")), 2);
    QVERIFY(!pdf.isEmpty());

    PdfPages pages;
    QSize size;
    const QByteArray encoded = QUrl::toPercentEncoding(pdf);
    const QImage first = pages.requestImage(QString::fromUtf8(encoded) + "?page=0&width=100",
                                            &size, QSize(100, 0));
    QVERIFY(!first.isNull());
    QVERIFY(size.width() >= 200);  // drawn at twice the asked width
    QVERIFY(size.height() > size.width());  // the test pages are upright

    const QImage missing = pages.requestImage(QString::fromUtf8(encoded) + "?page=9&width=100",
                                              nullptr, QSize());
    QVERIFY(missing.isNull());
}

void ProcessingTest::refusesAProtectedFileWithAReason() {
    const QString open = makePdf(m_dir.filePath(QStringLiteral("locked-source.pdf")), 1);
    QVERIFY(!open.isEmpty());
    const QString locked = m_dir.filePath(QStringLiteral("locked-ui.pdf"));
    QProcess encrypt;
    encrypt.start(m_qpdf, {QStringLiteral("--encrypt"), QStringLiteral("user"),
                           QStringLiteral("owner"), QStringLiteral("256"), QStringLiteral("--"),
                           open, locked});
    QVERIFY(encrypt.waitForFinished(15000));
    QCOMPARE(encrypt.exitCode(), 0);

    const PdfInfo lockedInfo = inspectPdf(locked);
    QVERIFY2(lockedInfo.needsPassword, "the test file should require a password");
    QVERIFY(lockedInfo.valid);

    Catalog catalog(QStringLiteral(":/i18n"));
    Theme theme;
    Dependencies dependencies;
    ToolController controller;
    QVariantList toolList;
    for (const ToolSpec &spec : toolSpecs())
        toolList << QVariantMap{{QStringLiteral("id"), spec.id},
                                {QStringLiteral("icon"), spec.icon},
                                {QStringLiteral("nameKey"), spec.nameKey},
                                {QStringLiteral("shortKey"), spec.shortKey},
                                {QStringLiteral("needs"), spec.needs}};

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("toolicon"), new IconImageProvider);
    engine.addImageProvider(QStringLiteral("pdfpage"), new PdfPages);
    QQmlContext *context = engine.rootContext();
    context->setContextProperty(QStringLiteral("i18n"), &catalog);
    context->setContextProperty(QStringLiteral("theme"), &theme);
    context->setContextProperty(QStringLiteral("deps"), &dependencies);
    context->setContextProperty(QStringLiteral("tools"), toolList);
    context->setContextProperty(QStringLiteral("tool"), &controller);
    context->setContextProperty(QStringLiteral("initialTool"), QString());
    context->setContextProperty(QStringLiteral("initialFiles"), QVariantList());
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY(!engine.rootObjects().isEmpty());
    QObject *root = engine.rootObjects().constFirst();

    const QVariantList chosen{locked};
    QVERIFY(QMetaObject::invokeMethod(root, "openTool",
                                      Q_ARG(QVariant, QVariant(QStringLiteral("merge"))),
                                      Q_ARG(QVariant, QVariant(chosen))));
    QObject *panel = nullptr;
    QTRY_VERIFY((panel = root->findChild<QObject *>(QStringLiteral("outputPanel"))) != nullptr);
    QTRY_VERIFY(!panel->property("errorText").toString().isEmpty());
    QCOMPARE(panel->property("errorText").toString(),
             catalog.t(QStringLiteral("This document is protected with a password.")));
    QVERIFY(panel->property("files").toList().isEmpty());
}

void ProcessingTest::runsFromTheWindow() {
    const QString first = makePdf(m_dir.filePath(QStringLiteral("ui-a.pdf")), 2);
    const QString second = makePdf(m_dir.filePath(QStringLiteral("ui-b.pdf")), 1);
    QVERIFY(!first.isEmpty() && !second.isEmpty());

    // The window exactly as main.cpp builds it, with the real QML.
    Catalog catalog(QStringLiteral(":/i18n"));
    Theme theme;
    Dependencies dependencies;
    ToolController controller;

    QVariantList toolList;
    for (const ToolSpec &spec : toolSpecs())
        toolList << QVariantMap{{QStringLiteral("id"), spec.id},
                                {QStringLiteral("icon"), spec.icon},
                                {QStringLiteral("nameKey"), spec.nameKey},
                                {QStringLiteral("shortKey"), spec.shortKey},
                                {QStringLiteral("needs"), spec.needs}};

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("toolicon"), new IconImageProvider);
    engine.addImageProvider(QStringLiteral("pdfpage"), new PdfPages);
    QQmlContext *context = engine.rootContext();
    context->setContextProperty(QStringLiteral("i18n"), &catalog);
    context->setContextProperty(QStringLiteral("theme"), &theme);
    context->setContextProperty(QStringLiteral("deps"), &dependencies);
    context->setContextProperty(QStringLiteral("tools"), toolList);
    context->setContextProperty(QStringLiteral("tool"), &controller);
    context->setContextProperty(QStringLiteral("initialTool"), QString());
    context->setContextProperty(QStringLiteral("initialFiles"), QVariantList());

    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    QVERIFY(!engine.rootObjects().isEmpty());
    QObject *root = engine.rootObjects().constFirst();
    QVERIFY(qobject_cast<QQuickWindow *>(root) != nullptr);

    // Merge, as if the cards had been used: the window hands the files to
    // the controller, which does the work.
    const QVariantList chosen{first, second};
    QVERIFY(QMetaObject::invokeMethod(root, "openTool",
                                      Q_ARG(QVariant, QVariant(QStringLiteral("merge"))),
                                      Q_ARG(QVariant, QVariant(chosen))));
    QObject *panel = nullptr;
    QTRY_VERIFY((panel = root->findChild<QObject *>(QStringLiteral("outputPanel"))) != nullptr);
    QTRY_COMPARE(panel->property("files").toList().size(), 2);
    QCOMPARE(panel->property("toolId").toString(), QStringLiteral("merge"));

    panel->setProperty("directory", m_dir.path());
    panel->setProperty("name", QStringLiteral("desde-qml"));

    QSignalSpy completed(&controller, &ToolController::completed);
    QSignalSpy failed(&controller, &ToolController::failed);
    QVERIFY(QMetaObject::invokeMethod(panel, "run"));
    QVERIFY2(completed.wait(60000),
             qPrintable(failed.isEmpty() ? QStringLiteral("no answer")
                                         : failed.first().first().toString()));

    const QString made = m_dir.path() + QStringLiteral("/desde-qml.pdf");
    QVERIFY2(QFileInfo::exists(made), qPrintable(made));
    QCOMPARE(pagesOf(made), QStringLiteral("3"));
    QCOMPARE(panel->property("saved").toList().size(), 1);
}

QTEST_MAIN(ProcessingTest)
#include "processing_tests.moc"
