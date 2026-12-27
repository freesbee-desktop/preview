#pragma once

#include <QImage>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QStringList>
#include <QVector>

namespace freesbee::preview {

enum class DocumentKind {
    None,
    Image,
    Pdf
};

struct DocumentMetadata {
    QString fileName;
    QString filePath;
    QString folderDisplay;
    QString formatLabel;
    qint64 fileSizeBytes = 0;
    QSize pixelSize;
    int pageCount = 0;
    QString pdfTitle;
    QString pdfAuthor;
    QString pdfVersion;
};

struct SearchMatch {
    int pageIndex = 0;
    // Normalized coordinates in [0.0, 1.0] relative to page width/height.
    QRectF normalizedRect;
};

struct ImageLoadResult {
    bool ok = false;
    QImage image;
    QSize originalSize;
    QString format;
    QString error;
};

} // namespace freesbee::preview
