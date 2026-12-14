#pragma once

#include <QSize>
#include <QString>
#include <QStringList>
#include <QVector>

// How the pictures become pages. The window offers these; img2pdf and the
// built-in writer both read the same struct.
struct ImagePageOptions {
    QString size = QStringLiteral("a4");            // a4, letter, oficio, original
    QString orientation = QStringLiteral("auto");   // auto, portrait, landscape
    QString fit = QStringLiteral("keep");           // keep, stretch
    double marginMm = 10.0;
};

// Every command is built as a list of arguments: no shell, no quoting, so a
// name with spaces or quotes is one argument and stays one.
QStringList mergeArguments(const QStringList &inputs, const QString &output);
QStringList extractArguments(const QString &input, const QVector<int> &pages, const QString &output);
QStringList splitArguments(const QString &input, int first, int last, const QString &output);
QStringList compressArguments(const QString &input, const QString &output, const QString &profile);
// Ghostscript, asked only to rewrite a damaged or owner-locked document into
// a clean temporary copy qpdf can read. The original is never touched.
QStringList repairArguments(const QString &input, const QString &output);
QStringList img2pdfArguments(const QString &image, const QString &output, const ImagePageOptions &options,
                             bool landscape);

// The page size img2pdf and the built-in writer should use: image size in
// points (72 per inch), allowing for the profile's orientation and margins.
struct PageSize {
    double width = 0;   // points
    double height = 0;
    bool fixed = false; // false when the picture's own size is used
};

PageSize pageSizeFor(const ImagePageOptions &options, const QSize &picturePixels, bool *landscape);

// Names: no directory separators, ".pdf" added when missing, and never an
// existing file.
QString cleanName(const QString &name, const QString &fallback);
QString pdfName(const QString &name);
QString uniquePath(const QString &directory, const QString &fileName);
