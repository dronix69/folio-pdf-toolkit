#include "tools.h"

QVector<ToolSpec> toolSpecs() {
    return {
        {QStringLiteral("merge"), QStringLiteral("merge.svg"),
         QStringLiteral("Merge PDFs"),
         QStringLiteral("Join several documents into one, in the order you choose."),
         {QStringLiteral("qpdf")}},
        {QStringLiteral("split"), QStringLiteral("split.svg"),
         QStringLiteral("Split PDF"),
         QStringLiteral("Break one document into ranges, or into a file per page."),
         {QStringLiteral("qpdf")}},
        {QStringLiteral("compress"), QStringLiteral("compress.svg"),
         QStringLiteral("Compress PDF"),
         QStringLiteral("Shrink a document with one of three quality profiles."),
         {QStringLiteral("ghostscript")}},
        {QStringLiteral("extract"), QStringLiteral("extract.svg"),
         QStringLiteral("Extract Pages"),
         QStringLiteral("Keep the pages you pick and save them as a new document."),
         {QStringLiteral("qpdf")}},
        {QStringLiteral("images"), QStringLiteral("images.svg"),
         QStringLiteral("Images to PDF"),
         QStringLiteral("Turn pictures into a PDF, without re-encoding the ones that don't need it."),
         {QStringLiteral("img2pdf")}},
    };
}
