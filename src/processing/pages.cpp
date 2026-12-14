#include "pages.h"

#include <QRegularExpression>

namespace {

// One "8" or "8-12", with any spaces around it.
bool readRange(const QString &token, int pageCount, int *first, int *last) {
    static const QRegularExpression single(QStringLiteral("^\\s*(\\d+)\\s*$"));
    static const QRegularExpression range(QStringLiteral("^\\s*(\\d+)\\s*-\\s*(\\d+)\\s*$"));
    if (const auto match = single.match(token); match.hasMatch()) {
        const int page = match.captured(1).toInt();
        if (page < 1 || page > pageCount)
            return false;
        *first = *last = page;
        return true;
    }
    if (const auto match = range.match(token); match.hasMatch()) {
        const int from = match.captured(1).toInt();
        const int to = match.captured(2).toInt();
        if (from < 1 || to > pageCount || from > to)
            return false;
        *first = from;
        *last = to;
        return true;
    }
    return false;
}

// Splits "1-3, 8" into "1-3" and "8", refusing empty pieces.
QStringList tokens(const QString &text, QString *errorKey) {
    QString cleaned = text;
    cleaned.replace(QLatin1Char(';'), QLatin1Char(','));
    QStringList pieces;
    for (const QString &piece : cleaned.split(QLatin1Char(','))) {
        if (piece.trimmed().isEmpty())
            continue;
        pieces << piece;
    }
    if (pieces.isEmpty() && errorKey)
        *errorKey = QStringLiteral("Write the pages to use, like 1-5, 8.");
    return pieces;
}

QVariantList noArguments() {
    return {};
}

}  // namespace

PageSelection parsePages(const QString &text, int pageCount) {
    PageSelection selection;
    const QStringList pieces = tokens(text, &selection.errorKey);
    if (pieces.isEmpty())
        return selection;

    for (const QString &piece : pieces) {
        int first = 0;
        int last = 0;
        if (!readRange(piece, pageCount, &first, &last)) {
            selection.pages.clear();
            selection.errorKey = QStringLiteral("Use page numbers from 1 to %1.");
            selection.errorArguments = {pageCount};
            return selection;
        }
        for (int page = first; page <= last; ++page)
            selection.pages << page;
    }
    return selection;
}

RangeSelection parseRanges(const QString &text, int pageCount) {
    RangeSelection selection;
    const QStringList pieces = tokens(text, &selection.errorKey);
    if (pieces.isEmpty())
        return selection;

    for (const QString &piece : pieces) {
        int first = 0;
        int last = 0;
        if (!readRange(piece, pageCount, &first, &last)) {
            selection.ranges.clear();
            selection.errorKey = QStringLiteral("Use page numbers from 1 to %1.");
            selection.errorArguments = {pageCount};
            return selection;
        }
        selection.ranges.append({first, last});
    }
    return selection;
}

QString pageSpec(const QVector<int> &pages) {
    QStringList spec;
    for (int page : pages)
        spec << QString::number(page);
    return spec.join(QLatin1Char(','));
}
