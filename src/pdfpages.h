#pragma once

#include <QHash>
#include <QImage>
#include <QQuickImageProvider>
#include <QSharedPointer>

class QPdfDocument;

// Page previews for the pages a document has, drawn by Qt PDF on this
// machine and cached: "image://pdfpage/<encoded path>?page=0&width=120".
class PdfPages : public QQuickImageProvider {
public:
    PdfPages();

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    QHash<QString, QSharedPointer<QPdfDocument>> m_documents;
    QHash<QString, QImage> m_cache;
};
