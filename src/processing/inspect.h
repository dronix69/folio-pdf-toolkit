#pragma once

#include <QSize>
#include <QString>

struct PdfInfo {
    bool valid = false;
    bool encrypted = false;        // any encryption, even one that opens
    bool needsPassword = false;    // a password has to be typed to open it
    bool damaged = false;          // qpdf --check reports errors
    int pages = 0;
    qint64 bytes = 0;
    QString path;
};

struct PictureInfo {
    bool valid = false;
    QSize pixels;
    QString format;
    qint64 bytes = 0;
    QString path;
};

// Validates by content, not by extension: Folio decides an action's
// availability by name alone, so this is where the real check happens.
PdfInfo inspectPdf(const QString &path);
PictureInfo inspectPicture(const QString &path);
