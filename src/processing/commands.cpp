#include "commands.h"

#include "pages.h"

#include <QFileInfo>
#include <QImage>
#include <QSizeF>
#include <QRegularExpression>

#include <utility>

QStringList mergeArguments(const QStringList &inputs, const QString &output) {
    QStringList arguments{QStringLiteral("--progress"), QStringLiteral("--empty"), QStringLiteral("--pages")};
    for (const QString &input : inputs)
        arguments << input << QStringLiteral("1-z");
    arguments << QStringLiteral("--") << output;
    return arguments;
}

QStringList extractArguments(const QString &input, const QVector<int> &pages, const QString &output) {
    return {QStringLiteral("--progress"), QStringLiteral("--empty"), QStringLiteral("--pages"),
            input, pageSpec(pages), QStringLiteral("--"), output};
}

QStringList splitArguments(const QString &input, int first, int last, const QString &output) {
    const QString spec = first == last ? QString::number(first)
                                       : QStringLiteral("%1-%2").arg(first).arg(last);
    return {QStringLiteral("--progress"), QStringLiteral("--empty"), QStringLiteral("--pages"),
            input, spec, QStringLiteral("--"), output};
}

QStringList compressArguments(const QString &input, const QString &output, const QString &profile) {
    QString setting = QStringLiteral("/ebook");
    if (profile == QLatin1String("light"))
        setting = QStringLiteral("/printer");
    else if (profile == QLatin1String("maximum"))
        setting = QStringLiteral("/screen");

    // -dSAFER keeps a document from reaching the filesystem or a device;
    // Ghostscript has made it the default since 9.50, and saying it keeps an
    // older one safe too.
    return {QStringLiteral("-dBATCH"), QStringLiteral("-dNOPAUSE"), QStringLiteral("-dSAFER"),
            QStringLiteral("-dNOOUTERSAVE"), QStringLiteral("-sDEVICE=pdfwrite"),
            QStringLiteral("-dCompatibilityLevel=1.7"),
            QStringLiteral("-dPDFSETTINGS=") + setting,
            QStringLiteral("-sOutputFile=") + output, input};
}

QStringList repairArguments(const QString &input, const QString &output) {
    // pdfwrite reads what qpdf won't, and writes a clean file with the same
    // pages. It touches nothing of the original.
    return {QStringLiteral("-dBATCH"), QStringLiteral("-dNOPAUSE"), QStringLiteral("-dSAFER"),
            QStringLiteral("-dNOOUTERSAVE"), QStringLiteral("-sDEVICE=pdfwrite"),
            QStringLiteral("-dCompatibilityLevel=1.7"),
            QStringLiteral("-sOutputFile=") + output, input};
}

QStringList img2pdfArguments(const QString &image, const QString &output, const ImagePageOptions &options,
                             bool landscape) {    QStringList arguments{QStringLiteral("--output"), output};
    if (options.size != QLatin1String("original")) {
        QString page;
        if (options.size == QLatin1String("letter"))
            page = QStringLiteral("Letter");
        else if (options.size == QLatin1String("oficio"))
            page = QStringLiteral("216mmx343mm");
        else
            page = QStringLiteral("A4");
        // A4^T turns the page on its side; a custom size is swapped here
        // rather than trusting img2pdf's syntax for it.
        if (landscape) {
            if (page.contains(QLatin1String("mm")))
                page = QStringLiteral("343mmx216mm");
            else
                page += QStringLiteral("^T");
        }
        arguments << QStringLiteral("--pagesize") << page;
        if (options.marginMm > 0)
            arguments << QStringLiteral("--border")
                      << QString::number(options.marginMm, 'f', 0) + QStringLiteral("mm");
        arguments << QStringLiteral("--fit")
                  << (options.fit == QLatin1String("stretch") ? QStringLiteral("exact")
                                                              : QStringLiteral("into"));
    }
    arguments << image;
    return arguments;
}

namespace {

double millimetresToPoints(double millimetres) {
    return millimetres * 72.0 / 25.4;
}

QSizeF fixedSize(const QString &size) {
    if (size == QLatin1String("letter"))
        return QSizeF(612, 792);  // 8.5 x 11 in
    if (size == QLatin1String("oficio"))
        return QSizeF(612, 972);  // 8.5 x 13.5 in
    return QSizeF(595.276, 841.89);  // A4
}

}  // namespace

PageSize pageSizeFor(const ImagePageOptions &options, const QSize &picturePixels, bool *landscape) {
    PageSize page;
    const bool sideways = options.orientation == QLatin1String("landscape")
                          || (options.orientation == QLatin1String("auto")
                              && picturePixels.width() > picturePixels.height());
    if (landscape)
        *landscape = sideways;

    if (options.size == QLatin1String("original")) {
        // The picture's pixels at its own resolution, 96 dpi when it says
        // nothing, so a screenshot and a phone photo both come out sane.
        const double dpi = 96.0;
        page.width = picturePixels.width() * 72.0 / dpi;
        page.height = picturePixels.height() * 72.0 / dpi;
        if (sideways && page.width < page.height)
            std::swap(page.width, page.height);
        page.fixed = false;
        return page;
    }

    QSizeF size = fixedSize(options.size);
    if (sideways)
        size.transpose();
    page.width = size.width();
    page.height = size.height();
    page.fixed = true;
    return page;
}

QString cleanName(const QString &name, const QString &fallback) {
    QString cleaned = name.trimmed();
    if (cleaned.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
        cleaned.chop(4);
    cleaned = cleaned.trimmed();
    if (cleaned.isEmpty())
        cleaned = fallback;
    if (cleaned.contains(QLatin1Char('/')) || cleaned.contains(QLatin1Char('\\'))
        || cleaned.contains(QLatin1Char('\0')))
        return {};
    return cleaned;
}

QString pdfName(const QString &name) {
    return name + QStringLiteral(".pdf");
}

QString uniquePath(const QString &directory, const QString &fileName) {
    QString base = fileName;
    if (base.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
        base.chop(4);
    QString candidate = directory + QLatin1Char('/') + pdfName(base);
    for (int copy = 2; QFileInfo::exists(candidate) && copy < 10000; ++copy)
        candidate = directory + QLatin1Char('/') + base + QStringLiteral(" (%1).pdf").arg(copy);
    return candidate;
}
