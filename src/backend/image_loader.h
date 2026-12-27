#pragma once

#include "preview_types.h"

#include <QImage>
#include <QSize>
#include <QString>

namespace freesbee::preview {

// Loads images safely with bounded allocation limits (against decompression bombs)
// and EXIF auto-orientation applied.
ImageLoadResult loadImageSafely(const QString &path, int maxDimension = 8192);
QImage loadThumbnailSafely(const QString &path, const QSize &targetSize);
QImage applyRotation(const QImage &image, int rotationDegrees);

} // namespace freesbee::preview
