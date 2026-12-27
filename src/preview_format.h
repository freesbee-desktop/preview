#pragma once

#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace freesbee::preview {

QString formatFileSize(qint64 bytes);
QString sanitizeText(const QString &raw, int maxLength = 200);
bool isPdfPath(const QString &path);
bool isSupportedImagePath(const QString &path);
bool isSupportedPreviewPath(const QString &path);
bool isSafeExternalUrl(const QString &url);
QString resolveLocalFilePath(const QString &input);
QStringList scanSiblingImages(const QString &imagePath, int maxCount = 2000);
double clampZoom(double zoom);
double nextZoomStep(double currentZoom, bool zoomIn);

} // namespace freesbee::preview
