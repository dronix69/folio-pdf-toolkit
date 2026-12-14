#include "inspect.h"

#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QPdfDocument>
#include <QProcess>
#include <QStandardPaths>

namespace {

QString qpdfProgram() {
    return QStandardPaths::findExecutable(QStringLiteral("qpdf"));
}

// qpdf answers some questions with its exit code: 0 yes, 2 no, 3 "not that
// kind of file". -1 means it didn't run.
int qpdfExit(const QString &pdf, const QString &question) {
    const QString program = qpdfProgram();
    if (program.isEmpty())
        return -1;
    QProcess process;
    process.start(program, {question, pdf});
    if (!process.waitForFinished(15000))
        return -1;
    return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
}

// The page count from the file itself, for when qpdf can't read it but the
// document opens anyway (Qt PDF is lenient with damaged files).
int pagesFromQt(const QString &pdf, bool *ok) {
    QPdfDocument document;
    document.load(pdf);
    const bool ready = document.status() == QPdfDocument::Status::Ready;
    *ok = ready && document.pageCount() > 0;
    return ready ? document.pageCount() : 0;
}

}  // namespace

PdfInfo inspectPdf(const QString &path) {
    PdfInfo info;
    info.path = path;
    const QFileInfo file(path);
    info.bytes = file.size();
    if (!file.isFile() || !file.isReadable())
        return info;

    // The header, read here rather than trusted from the name.
    QFile handle(path);
    if (!handle.open(QIODevice::ReadOnly))
        return info;
    const QByteArray head = handle.read(1024);
    if (!head.contains("%PDF-"))
        return info;
    info.valid = true;

    const bool haveQpdf = !qpdfProgram().isEmpty();
    if (haveQpdf) {
        // Only a user password stands in the way. Owner-only encryption (a
        // common thing in bank statements) opens with no password at all.
        info.needsPassword = qpdfExit(path, QStringLiteral("--requires-password")) == 0;
        info.encrypted = qpdfExit(path, QStringLiteral("--is-encrypted")) == 0;
        // 0 is clean, 3 is warnings only, 2 is errors: those last ones are
        // repaired before qpdf is asked to do anything with them.
        info.damaged = qpdfExit(path, QStringLiteral("--check")) == 2;
    }

    if (info.needsPassword) {
        info.pages = 0;
        return info;
    }

    bool counted = false;
    if (haveQpdf) {
        QProcess process;
        process.start(qpdfProgram(), {QStringLiteral("--show-npages"), path});
        if (process.waitForFinished(15000)
            && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0) {
            bool number = false;
            const int pages = QString::fromUtf8(process.readAllStandardOutput()).trimmed().toInt(&number);
            counted = number;
            info.pages = pages;
        }
    }
    if (!counted)
        info.pages = pagesFromQt(path, &counted);

    if (!counted)
        info.valid = false;
    return info;
}

PictureInfo inspectPicture(const QString &path) {
    PictureInfo info;
    info.path = path;
    info.bytes = QFileInfo(path).size();

    QImageReader reader(path);
    reader.setAutoTransform(true);
    info.format = QString::fromLatin1(reader.format()).toLower();
    if (!reader.canRead())
        return info;
    // img2pdf passes JPEG and PNG through untouched; anything else would be
    // converted behind the person's back, so it is not offered.
    if (info.format != QLatin1String("jpg") && info.format != QLatin1String("jpeg")
        && info.format != QLatin1String("png"))
        return info;
    info.pixels = reader.size();
    info.valid = info.pixels.isValid() && !info.pixels.isEmpty();
    return info;
}
