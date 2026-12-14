#include "toolcontroller.h"

#include "processing/commands.h"
#include "processing/inspect.h"
#include "processing/pages.h"
#include "processing/pictures.h"
#include "processing/runner.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>

namespace {

QStringList asStrings(const QVariant &value) {
    if (value.typeId() == QMetaType::QStringList)
        return value.toStringList();
    QStringList list;
    for (const QVariant &item : value.toList())
        list << item.toString();
    return list;
}

QString padded(int value, int width) {
    QString text = QString::number(value);
    while (text.size() < width)
        text.prepend(QLatin1Char('0'));
    return text;
}

QString lastLine(const QByteArray &output) {
    const QList<QByteArray> lines = output.trimmed().split('\n');
    for (auto it = lines.crbegin(); it != lines.crend(); ++it) {
        const QString line = QString::fromUtf8(*it).trimmed();
        if (!line.isEmpty())
            return line.left(300);
    }
    return {};
}

// The process's exit code, or -1 when it didn't finish. qpdf --check uses 3
// for "only warnings", which is still a file that can be used.
int runQuiet(const QString &program, const QStringList &arguments, QByteArray *output, int timeout) {
    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start(program, arguments);
    if (!process.waitForFinished(timeout))
        return -1;
    if (output)
        *output = process.readAll();
    return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
}

// A produced file has to be a PDF, and the right number of pages when we
// know how many to expect.
bool checkedResult(const QString &path, int expectedPages, QString *why) {
    const QFileInfo file(path);
    if (!file.isFile() || file.size() <= 0) {
        *why = QStringLiteral("the file is empty");
        return false;
    }
    QFile handle(path);
    if (!handle.open(QIODevice::ReadOnly)) {
        *why = QStringLiteral("the file can't be read");
        return false;
    }
    const bool header = handle.read(1024).contains("%PDF-");
    handle.close();
    if (!header) {
        *why = QStringLiteral("the result isn't a PDF");
        return false;
    }

    const QString qpdf = QStandardPaths::findExecutable(QStringLiteral("qpdf"));
    if (qpdf.isEmpty())
        return true;
    QByteArray said;
    const int check = runQuiet(qpdf, {QStringLiteral("--check"), path}, &said, 20000);
    if (check != 0 && check != 3) {
        *why = lastLine(said);
        if (why->isEmpty())
            *why = QStringLiteral("qpdf couldn't check it");
        return false;
    }
    if (expectedPages < 0)
        return true;
    if (runQuiet(qpdf, {QStringLiteral("--show-npages"), path}, &said, 15000) != 0) {
        *why = lastLine(said);
        return false;
    }
    bool number = false;
    const int pages = said.trimmed().toInt(&number);
    if (!number || pages != expectedPages) {
        *why = QStringLiteral("expected %1 pages, found %2").arg(expectedPages).arg(pages);
        return false;
    }
    return true;
}

bool oneOf(const QString &value, const QStringList &allowed) {
    return allowed.contains(value);
}

}  // namespace

ToolController::ToolController(QObject *parent) : QObject(parent) {}

ToolController::~ToolController() = default;

QVariantMap ToolController::inspect(const QString &path) const {
    QVariantMap answer;
    const QFileInfo file(path);
    answer.insert(QStringLiteral("path"), path);
    answer.insert(QStringLiteral("name"), file.fileName());
    answer.insert(QStringLiteral("bytes"), file.size());
    answer.insert(QStringLiteral("exists"), file.isFile());

    const PdfInfo pdf = inspectPdf(path);
    if (pdf.valid || pdf.encrypted || path.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive)) {
        answer.insert(QStringLiteral("kind"), QStringLiteral("pdf"));
        answer.insert(QStringLiteral("valid"), pdf.valid);
        // What the window needs: encryption alone is fine, a password to type
        // is not, and a damaged file is repaired before it is used.
        answer.insert(QStringLiteral("encrypted"), pdf.encrypted);
        answer.insert(QStringLiteral("needsPassword"), pdf.needsPassword);
        answer.insert(QStringLiteral("damaged"), pdf.damaged);
        answer.insert(QStringLiteral("pages"), pdf.pages);
        return answer;
    }

    const PictureInfo picture = inspectPicture(path);
    answer.insert(QStringLiteral("kind"), QStringLiteral("picture"));
    answer.insert(QStringLiteral("valid"), picture.valid);
    answer.insert(QStringLiteral("width"), picture.pixels.width());
    answer.insert(QStringLiteral("height"), picture.pixels.height());
    answer.insert(QStringLiteral("format"), picture.format);
    return answer;
}

QString ToolController::directoryOf(const QString &path) const {
    if (!path.isEmpty()) {
        const QString folder = QFileInfo(path).absolutePath();
        if (QFileInfo(folder).isDir())
            return folder;
    }
    const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (!documents.isEmpty() && QFileInfo(documents).isDir())
        return documents;
    return QDir::homePath();
}

QString ToolController::suggestedName(const QString &tool, const QString &path) const {
    const QString base = QFileInfo(path).completeBaseName();
    if (tool == QLatin1String("merge"))
        return QStringLiteral("merged");
    if (tool == QLatin1String("extract"))
        return base.isEmpty() ? QStringLiteral("pages") : base + QStringLiteral("-pages");
    if (tool == QLatin1String("split"))
        return base.isEmpty() ? QStringLiteral("split") : base + QStringLiteral("-split");
    if (tool == QLatin1String("compress"))
        return base.isEmpty() ? QStringLiteral("compressed") : base + QStringLiteral("-compressed");
    return QStringLiteral("pictures");
}

bool ToolController::fail(const QString &key, const QVariantList &arguments) {
    reset();
    if (m_busy) {
        m_busy = false;
        emit busyChanged();
    }
    emit failed(key, arguments);
    return false;
}

void ToolController::reset() {
    m_temporary.clear();
    m_names.clear();
    m_expected.clear();
    m_inputs.clear();
    m_temp.reset();
    m_tool.clear();
    m_directory.clear();
    m_progress = 0;
}

void ToolController::setProgress(int percent) {
    m_progress = qBound(0, percent, 100);
    emit progressChanged();
}

void ToolController::cancel() {
    if (m_runner)
        m_runner->cancel();
}

bool ToolController::start(const QVariantMap &request) {
    if (m_busy)
        return fail(QStringLiteral("Another operation is still running."));

    const QString tool = request.value(QStringLiteral("tool")).toString();
    const QStringList files = asStrings(request.value(QStringLiteral("files")));
    const QString directory = request.value(QStringLiteral("directory")).toString().trimmed();
    const bool pictures = tool == QLatin1String("images");

    if (!oneOf(tool, {QStringLiteral("merge"), QStringLiteral("split"), QStringLiteral("compress"),
                      QStringLiteral("extract"), QStringLiteral("images")}))
        return fail(QStringLiteral("That tool isn't available."));

    if (files.isEmpty())
        return fail(pictures ? QStringLiteral("Choose at least one picture.")
                      : tool == QLatin1String("merge")
                          ? QStringLiteral("Choose at least one PDF.")
                          : QStringLiteral("Choose a PDF."));

    const QFileInfo folder(directory);
    if (!folder.isDir() || !folder.isWritable())
        return fail(QStringLiteral("That folder can't be written to."));

    const QString fallback = suggestedName(tool, files.first());
    const QString name = cleanName(request.value(QStringLiteral("name")).toString(), fallback);
    if (name.isEmpty())
        return fail(QStringLiteral("The name can't contain / or \\."));

    const QString qpdf = QStandardPaths::findExecutable(QStringLiteral("qpdf"));
    const QString ghostscript = QStandardPaths::findExecutable(QStringLiteral("gs"));
    const QString img2pdf = QStandardPaths::findExecutable(QStringLiteral("img2pdf"));

    m_tool = tool;
    m_directory = directory;
    m_inputs = files;
    m_temp = std::make_unique<QTemporaryDir>(directory + QStringLiteral("/.pdf-toolkit-XXXXXX"));
    if (!m_temp->isValid()) {
        m_temp.reset();
        return fail(QStringLiteral("That folder can't be written to."));
    }

    QList<Runner::Step> steps;
    QString statusKey;
    QVariantList statusArguments;

    auto badPdf = [this](const QString &path, const PdfInfo &info) {
        if (info.needsPassword)
            return fail(QStringLiteral("This document is protected with a password."));
        return fail(QStringLiteral("%1 isn't a valid PDF."), {QFileInfo(path).fileName()});
    };

    // qpdf refuses some damaged files and some that only carry an owner
    // password. Ghostscript reads both, so a clean copy is made first and
    // qpdf works on that; the original is never opened for writing.
    QStringList inputs = files;
    QList<Runner::Step> repairs;
    if (tool != QLatin1String("images") && tool != QLatin1String("compress")) {
        for (qsizetype index = 0; index < files.size(); ++index) {
            const PdfInfo info = inspectPdf(files.at(index));
            if (info.needsPassword || !info.valid)
                return badPdf(files.at(index), info);
            if (!info.damaged && !info.encrypted)
                continue;
            if (ghostscript.isEmpty())
                return fail(QStringLiteral(
                    "This document is damaged and Ghostscript isn't installed to repair it."));
            const QString repaired =
                m_temp->filePath(QStringLiteral("repaired-%1.pdf").arg(index + 1));
            repairs << Runner::Step{ghostscript, repairArguments(files.at(index), repaired), {}, 0};
            inputs[index] = repaired;
        }
    }

    if (tool == QLatin1String("merge")) {
        if (qpdf.isEmpty())
            return fail(QStringLiteral("qpdf isn't installed. Install it to use this tool."));
        int pages = 0;
        for (const QString &file : files) {
            const PdfInfo info = inspectPdf(file);
            if (info.needsPassword || !info.valid)
                return badPdf(file, info);
            pages += info.pages;
        }
        const QString output = m_temp->filePath(QStringLiteral("result.pdf"));
        m_temporary << output;
        m_names << name;
        m_expected << pages;
        steps = repairs;
        steps << Runner::Step{qpdf, mergeArguments(inputs, output), {}, 0};
        statusKey = QStringLiteral("Merging %1 documents…");
        statusArguments = {int(files.size())};

    } else if (tool == QLatin1String("extract")) {
        if (qpdf.isEmpty())
            return fail(QStringLiteral("qpdf isn't installed. Install it to use this tool."));
        const PdfInfo info = inspectPdf(files.first());
        if (info.needsPassword || !info.valid)
            return badPdf(files.first(), info);
        const PageSelection selection =
            parsePages(request.value(QStringLiteral("pages")).toString(), info.pages);
        if (!selection.errorKey.isEmpty())
            return fail(selection.errorKey, selection.errorArguments);
        if (selection.pages.isEmpty())
            return fail(QStringLiteral("Write the pages to use, like 1-5, 8."));
        const QString output = m_temp->filePath(QStringLiteral("result.pdf"));
        m_temporary << output;
        m_names << name;
        m_expected << selection.pages.size();
        steps = repairs;
        steps << Runner::Step{qpdf, extractArguments(inputs.first(), selection.pages, output), {}, 0};
        statusKey = QStringLiteral("Extracting %1 pages…");
        statusArguments = {int(selection.pages.size())};

    } else if (tool == QLatin1String("split")) {
        if (qpdf.isEmpty())
            return fail(QStringLiteral("qpdf isn't installed. Install it to use this tool."));
        const PdfInfo info = inspectPdf(files.first());
        if (info.needsPassword || !info.valid)
            return badPdf(files.first(), info);
        if (info.pages < 1)
            return fail(QStringLiteral("This document has no pages."));

        const QString mode = request.value(QStringLiteral("mode")).toString();
        QVector<QPair<int, int>> ranges;
        if (mode == QLatin1String("ranges")) {
            const RangeSelection selection =
                parseRanges(request.value(QStringLiteral("ranges")).toString(), info.pages);
            if (!selection.errorKey.isEmpty())
                return fail(selection.errorKey, selection.errorArguments);
            if (selection.ranges.isEmpty())
                return fail(QStringLiteral("Write the pages to use, like 1-5, 8."));
            ranges = selection.ranges;
        } else {
            for (int page = 1; page <= info.pages; ++page)
                ranges.append({page, page});
        }
        if (ranges.size() > 500)
            return fail(QStringLiteral("Too many files: use ranges for this document."));

        steps = repairs;
        const int width = QString::number(info.pages).size();
        for (qsizetype index = 0; index < ranges.size(); ++index) {
            const auto [first, last] = ranges.at(index);
            const QString part =
                m_temp->filePath(QStringLiteral("part-%1.pdf").arg(index + 1, 3, 10, QLatin1Char('0')));
            m_temporary << part;
            m_names << (first == last ? name + QStringLiteral("-") + padded(first, width)
                                      : name + QStringLiteral("-") + QString::number(first)
                                            + QStringLiteral("-") + QString::number(last));
            m_expected << (last - first + 1);
            steps << Runner::Step{qpdf, splitArguments(inputs.first(), first, last, part), {}, 0};
        }
        statusKey = QStringLiteral("Splitting into %1 files…");
        statusArguments = {int(ranges.size())};

    } else if (tool == QLatin1String("compress")) {
        if (ghostscript.isEmpty())
            return fail(QStringLiteral("Ghostscript isn't installed. Install it to use this tool."));
        const PdfInfo info = inspectPdf(files.first());
        if (info.needsPassword || !info.valid)
            return badPdf(files.first(), info);
        const QString profile = request.value(QStringLiteral("profile")).toString();
        if (!oneOf(profile, {QStringLiteral("light"), QStringLiteral("recommended"),
                             QStringLiteral("maximum")}))
            return fail(QStringLiteral("That compression profile isn't available."));

        const QString output = m_temp->filePath(QStringLiteral("result.pdf"));
        m_temporary << output;
        m_names << name;
        m_expected << info.pages;
        steps << Runner::Step{ghostscript, compressArguments(files.first(), output, profile), {}, info.pages};
        statusKey = QStringLiteral("Compressing…");
        statusArguments = {};

    } else {  // images
        ImagePageOptions options;
        options.size = request.value(QStringLiteral("size"), QStringLiteral("a4")).toString();
        options.orientation =
            request.value(QStringLiteral("orientation"), QStringLiteral("auto")).toString();
        options.fit = request.value(QStringLiteral("fit"), QStringLiteral("keep")).toString();
        options.marginMm = request.value(QStringLiteral("margin"), 10.0).toDouble();
        if (!oneOf(options.size, {QStringLiteral("a4"), QStringLiteral("letter"),
                                  QStringLiteral("oficio"), QStringLiteral("original")})
            || !oneOf(options.orientation, {QStringLiteral("auto"), QStringLiteral("portrait"),
                                            QStringLiteral("landscape")})
            || !oneOf(options.fit, {QStringLiteral("keep"), QStringLiteral("stretch")})
            || options.marginMm < 0 || options.marginMm > 50)
            return fail(QStringLiteral("Those picture options aren't available."));

        QList<QPair<QString, QSize>> checked;
        for (const QString &file : files) {
            const PictureInfo picture = inspectPicture(file);
            if (!picture.valid)
                return fail(QStringLiteral("%1 isn't a JPG, JPEG or PNG picture."),
                            {QFileInfo(file).fileName()});
            checked.append({file, picture.pixels});
        }

        const bool useImg2pdf = !img2pdf.isEmpty() && (files.size() == 1 || !qpdf.isEmpty());
        const QString output = m_temp->filePath(QStringLiteral("result.pdf"));
        m_temporary << output;
        m_names << name;
        m_expected << files.size();

        if (useImg2pdf) {
            QStringList parts;
            for (qsizetype index = 0; index < checked.size(); ++index) {
                bool landscape = false;
                pageSizeFor(options, checked.at(index).second, &landscape);
                const QString part = m_temp->filePath(
                    QStringLiteral("part-%1.pdf").arg(index + 1, 3, 10, QLatin1Char('0')));
                parts << part;
                steps << Runner::Step{img2pdf,
                                      img2pdfArguments(checked.at(index).first, part, options, landscape),
                                      {}, 0};
            }
            if (parts.size() > 1) {
                steps << Runner::Step{qpdf, mergeArguments(parts, output), {}, 0};
            } else {
                bool landscape = false;
                pageSizeFor(options, checked.first().second, &landscape);
                steps.clear();
                steps << Runner::Step{img2pdf,
                                      img2pdfArguments(checked.first().first, output, options, landscape),
                                      {}, 0};
            }
        } else {
            const QStringList images = files;
            steps << Runner::Step{
                {}, {}, [images, options, output](const std::function<void(int)> &progress,
                                                 const std::atomic<bool> &stop, QString *error) {
                    return writePictures(images, output, options, progress, stop, error);
                }, int(files.size())};
        }
        statusKey = QStringLiteral("Adding %1 pictures…");
        statusArguments = {int(files.size())};
    }

    if (!repairs.isEmpty()) {
        statusKey = QStringLiteral("Repairing %1 documents…");
        statusArguments = {int(repairs.size())};
    }

    m_busy = true;
    m_progress = 0;
    emit busyChanged();
    emit progressChanged();
    emit status(statusKey, statusArguments);

    m_runner = new Runner(this);
    connect(m_runner, &Runner::progress, this, &ToolController::setProgress);
    connect(m_runner, &Runner::finished, this, &ToolController::operationFinished);
    m_runner->run(steps);
    return true;
}

void ToolController::operationFinished(const QString &error, bool wasCancelled) {
    Runner *runner = m_runner;
    m_runner = nullptr;
    if (runner)
        runner->deleteLater();

    if (wasCancelled) {
        reset();
        m_busy = false;
        emit busyChanged();
        emit cancelled();
        return;
    }
    if (!error.isEmpty()) {
        fail(QStringLiteral("The operation failed: %1."), {error});
        return;
    }

    emit status(QStringLiteral("Checking the result…"), {});
    for (qsizetype index = 0; index < m_temporary.size(); ++index) {
        QString why;
        if (!checkedResult(m_temporary.at(index), m_expected.value(index, -1), &why)) {
            fail(QStringLiteral("The result couldn't be checked: %1."), {why});
            return;
        }
    }

    QStringList saved;
    for (qsizetype index = 0; index < m_temporary.size(); ++index) {
        const QString destination = uniquePath(m_directory, m_names.value(index));
        if (!QFile::rename(m_temporary.at(index), destination)
            && !QFile::copy(m_temporary.at(index), destination)) {
            fail(QStringLiteral("The result couldn't be saved: %1."), {destination});
            return;
        }
        saved << destination;
    }

    reset();
    m_busy = false;
    emit busyChanged();
    emit completed(saved);
}
