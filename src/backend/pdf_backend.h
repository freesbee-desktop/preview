#pragma once

#include "preview_types.h"

#include <QImage>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QVector>
#include <memory>

namespace freesbee::preview {

// Backend-agnostic interface for PDF rendering and text search.
// Implemented by PopplerPdfBackend (FreeBSD/Linux poppler-qt6) and
// QtPdfBackend (Qt6::Pdf fallback).
class PdfBackend {
public:
    virtual ~PdfBackend() = default;

    virtual bool isAvailable() const = 0;
    virtual bool open(const QString &path, QString &errorOut) = 0;
    virtual void close() = 0;

    virtual int pageCount() const = 0;
    virtual QSizeF pagePointSize(int pageIndex) const = 0;
    virtual QImage renderPage(int pageIndex,
                              const QSize &targetSize,
                              const QVector<SearchMatch> &highlights,
                              int activeMatchIndex) = 0;
    virtual QVector<SearchMatch> search(const QString &query) = 0;

    virtual QString title() const = 0;
    virtual QString author() const = 0;
    virtual QString pdfVersion() const = 0;
};

std::unique_ptr<PdfBackend> createPdfBackend();

void paintSearchHighlights(QImage &pageImage,
                           int pageIndex,
                           const QVector<SearchMatch> &highlights,
                           int activeMatchIndex);

} // namespace freesbee::preview
