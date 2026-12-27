#pragma once

#include "preview_types.h"

#include <QImage>
#include <QSize>
#include <QString>
#include <QVector>

namespace freesbee::preview {

struct DemoImageInfo {
    QString fileName;
    QString palette;
    QSize logicalSize;
    qint64 fakeFileSize = 0;
};

QVector<DemoImageInfo> demoGalleryItems();
QImage renderDemoImage(int index, const QSize &size);

int demoPdfPageCount();
QImage renderDemoPdfPage(int pageIndex, const QSize &size, const QVector<SearchMatch> &highlights, int activeMatchIndex);
QVector<SearchMatch> searchDemoPdf(const QString &query);

} // namespace freesbee::preview
