#pragma once

#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>

// A page range as a person writes it: "1-5,8,12-13". Order is kept, so
// "3,1,2" is a valid way to reorder pages for extraction.
struct PageSelection {
    QVector<int> pages;
    QString errorKey;
    QVariantList errorArguments;
};

struct RangeSelection {
    QVector<QPair<int, int>> ranges;  // first, last, both inclusive
    QString errorKey;
    QVariantList errorArguments;
};

PageSelection parsePages(const QString &text, int pageCount);
RangeSelection parseRanges(const QString &text, int pageCount);

// "1,3,5-7", in the order given.
QString pageSpec(const QVector<int> &pages);
