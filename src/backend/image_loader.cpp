#include "backend/image_loader.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QImageReader>
#include <QTransform>

namespace freesbee::preview {

namespace {
constexpr int kMaxAllocationMb = 256;
constexpr qint64 kMaxImageFileBytes = 128LL * 1024LL * 1024LL;
}

ImageLoadResult loadImageSafely(const QString &path, int maxDimension)
{
    QImageReader::setAllocationLimit(kMaxAllocationMb);

    ImageLoadResult result;
    const QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile()) {
        result.ok = false;
        result.error = QCoreApplication::translate("PreviewBackend", "Could not read image file.");
        return result;
    }
    if (fi.size() > kMaxImageFileBytes) {
        result.ok = false;
        result.error = QCoreApplication::translate("PreviewBackend", "Image file exceeds the 128 MiB safety limit.");
        return result;
    }
    QImageReader reader(path);
    reader.setAutoTransform(true);

    const QByteArray fmt = reader.format();
    result.format = QString::fromLatin1(fmt).toUpper();

    const QSize declaredSize = reader.size();
    result.originalSize = declaredSize;

    // For very large vector or raster images, scale down during decode to stay within memory bounds.
    if (declaredSize.isValid() && (declaredSize.width() > maxDimension || declaredSize.height() > maxDimension)) {
        const QSize clamped = declaredSize.scaled(maxDimension, maxDimension, Qt::KeepAspectRatio);
        reader.setScaledSize(clamped);
    }

    QImage img = reader.read();
    if (img.isNull()) {
        result.ok = false;
        result.error = reader.errorString().isEmpty()
            ? QCoreApplication::translate("PreviewBackend", "Could not read image file.")
            : reader.errorString();
        return result;
    }

    if (!result.originalSize.isValid())
        result.originalSize = img.size();
    if (result.format.isEmpty())
        result.format = QStringLiteral("IMG");

    result.ok = true;
    result.image = img;
    return result;
}

QImage loadThumbnailSafely(const QString &path, const QSize &targetSize)
{
    QImageReader::setAllocationLimit(kMaxAllocationMb);

    const QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile() || fi.size() > kMaxImageFileBytes)
        return {};

    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize sz = reader.size();
    if (sz.isValid() && !targetSize.isEmpty()) {
        reader.setScaledSize(sz.scaled(targetSize, Qt::KeepAspectRatio));
    }

    QImage img = reader.read();
    if (!img.isNull() && !targetSize.isEmpty()) {
        if (img.width() > targetSize.width() || img.height() > targetSize.height())
            img = img.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return img;
}

QImage applyRotation(const QImage &image, int rotationDegrees)
{
    const int norm = ((rotationDegrees % 360) + 360) % 360;
    if (norm == 0 || image.isNull())
        return image;
    QTransform xform;
    xform.rotate(static_cast<qreal>(norm));
    return image.transformed(xform, Qt::SmoothTransformation);
}

} // namespace freesbee::preview
