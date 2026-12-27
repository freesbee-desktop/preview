#include "preview_controller.h"
#include "backend/demo_content.h"
#include "backend/image_loader.h"
#include "preview_format.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QMutexLocker>
#include <QStandardPaths>
#include <QUrl>
#include <QVariantMap>

using namespace freesbee::preview;

PreviewController::PreviewController(bool startDark, QObject *parent)
    : QObject(parent)
    , m_startDark(startDark)
    , m_pdfBackend(createPdfBackend())
{
    m_lastFolder = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (m_lastFolder.isEmpty())
        m_lastFolder = QDir::homePath();
}

QString PreviewController::appVersion() const
{
    return QStringLiteral(PREVIEW_VERSION);
}

QString PreviewController::windowTitle() const
{
    if (!hasDocument())
        return tr("Preview");
    return QStringLiteral("%1 — %2").arg(m_meta.fileName, tr("Preview"));
}

int PreviewController::itemCount() const
{
    if (m_kind == DocumentKind::Image)
        return m_demoMode ? demoGalleryItems().size() : m_siblingImages.size();
    if (m_kind == DocumentKind::Pdf)
        return m_meta.pageCount;
    return 0;
}

QString PreviewController::mainImageSource() const
{
    if (!hasDocument())
        return {};
    if (m_kind == DocumentKind::Image && !m_demoMode) {
        QMutexLocker lock(&m_mutex);
        if (m_cachedImage.isNull())
            return {};
    }
    return QStringLiteral("image://preview/main/%1/%2").arg(m_revision).arg(m_currentIndex);
}

int PreviewController::contentPixelWidth() const
{
    if (m_kind == DocumentKind::Image) {
        const bool swapped = (m_rotation % 180) != 0;
        const int w = swapped ? m_meta.pixelSize.height() : m_meta.pixelSize.width();
        return qMax(1, w);
    }
    if (m_kind == DocumentKind::Pdf) {
        if (m_demoMode)
            return 840;
        QMutexLocker lock(&m_mutex);
        const QSizeF pt = m_pdfBackend ? m_pdfBackend->pagePointSize(m_currentIndex) : QSizeF(595.0, 842.0);
        const bool swapped = (m_rotation % 180) != 0;
        const double pts = swapped ? pt.height() : pt.width();
        return qMax(100, qRound(pts * (150.0 / 72.0)));
    }
    return 1;
}

int PreviewController::contentPixelHeight() const
{
    if (m_kind == DocumentKind::Image) {
        const bool swapped = (m_rotation % 180) != 0;
        const int h = swapped ? m_meta.pixelSize.width() : m_meta.pixelSize.height();
        return qMax(1, h);
    }
    if (m_kind == DocumentKind::Pdf) {
        if (m_demoMode)
            return 1080;
        QMutexLocker lock(&m_mutex);
        const QSizeF pt = m_pdfBackend ? m_pdfBackend->pagePointSize(m_currentIndex) : QSizeF(595.0, 842.0);
        const bool swapped = (m_rotation % 180) != 0;
        const double pts = swapped ? pt.width() : pt.height();
        return qMax(100, qRound(pts * (150.0 / 72.0)));
    }
    return 1;
}

void PreviewController::setZoom(double zoom)
{
    const double clamped = clampZoom(zoom);
    m_fitToWindow = false;
    if (!qFuzzyCompare(m_zoom, clamped))
        m_zoom = clamped;
    emit zoomChanged();
}

QString PreviewController::zoomText() const
{
    return QStringLiteral("%1%").arg(qRound(m_zoom * 100.0));
}

void PreviewController::setFitToWindow(bool fit)
{
    if (m_fitToWindow == fit)
        return;
    m_fitToWindow = fit;
    if (fit)
        m_zoom = 1.0;
    emit zoomChanged();
}

QString PreviewController::statusLeft() const
{
    if (!hasDocument())
        return tr("Open an image or PDF document to begin.");

    if (m_kind == DocumentKind::Image) {
        return QStringLiteral("%1  ·  %2 × %3  ·  %4  ·  %5")
            .arg(m_meta.fileName)
            .arg(m_meta.pixelSize.width())
            .arg(m_meta.pixelSize.height())
            .arg(m_meta.formatLabel, formatFileSize(m_meta.fileSizeBytes));
    }

    const QString ver = m_meta.pdfVersion.isEmpty() ? QStringLiteral("PDF") : m_meta.pdfVersion;
    return tr("%1  ·  %2 pages  ·  %3  ·  %4")
        .arg(m_meta.fileName)
        .arg(m_meta.pageCount)
        .arg(ver, formatFileSize(m_meta.fileSizeBytes));
}

QString PreviewController::statusRight() const
{
    if (!hasDocument())
        return {};
    if (m_kind == DocumentKind::Image) {
        return tr("%1 of %2 in %3")
            .arg(m_currentIndex + 1)
            .arg(itemCount())
            .arg(m_meta.folderDisplay);
    }
    return tr("Page %1 of %2").arg(m_currentIndex + 1).arg(m_meta.pageCount);
}

QString PreviewController::fileSizeText() const
{
    return formatFileSize(m_meta.fileSizeBytes);
}

QString PreviewController::dimensionsText() const
{
    if (m_kind == DocumentKind::Image)
        return QStringLiteral("%1 × %2 px").arg(m_meta.pixelSize.width()).arg(m_meta.pixelSize.height());
    if (m_kind == DocumentKind::Pdf)
        return tr("%1 pages").arg(m_meta.pageCount);
    return QStringLiteral("—");
}

QString PreviewController::searchStatusText() const
{
    if (m_searchQuery.trimmed().isEmpty())
        return {};
    if (m_searchMatches.isEmpty())
        return tr("0 matches");
    return QStringLiteral("%1 / %2").arg(m_activeMatchIndex + 1).arg(m_searchMatches.size());
}

bool PreviewController::openFile(const QString &path)
{
    clearError();
    const QString cleanPath = resolveLocalFilePath(path);
    if (cleanPath.isEmpty()) {
        setError(tr("Only local files can be opened."));
        return false;
    }

    const QFileInfo fi(cleanPath);
    if (!fi.exists() || !fi.isFile()) {
        setError(tr("File not found: %1").arg(sanitizeText(cleanPath)));
        return false;
    }

    m_lastFolder = fi.absolutePath();

    if (isPdfPath(fi.absoluteFilePath()))
        return openPdfFile(fi.absoluteFilePath());
    if (isSupportedImagePath(fi.absoluteFilePath()))
        return openImageFile(fi.absoluteFilePath());

    setError(tr("Unsupported file format: %1").arg(sanitizeText(fi.fileName())));
    return false;
}

bool PreviewController::openImageFile(const QString &path)
{
    const QFileInfo fi(path);
    const QStringList siblings = scanSiblingImages(fi.absoluteFilePath());
    const int idx = qMax(0, siblings.indexOf(fi.absoluteFilePath()));

    {
        QMutexLocker lock(&m_mutex);
        if (m_pdfBackend)
            m_pdfBackend->close();
        m_cachedImage = QImage();
    }

    m_demoMode = false;
    m_kind = DocumentKind::Image;
    m_siblingImages = siblings;
    m_currentIndex = idx;
    m_rotation = 0;
    m_zoom = 1.0;
    m_fitToWindow = true;
    m_searchQuery.clear();
    m_searchMatches.clear();
    m_activeMatchIndex = -1;

    loadCurrentImageIntoCache();
    if (m_cachedImage.isNull()) {
        m_kind = DocumentKind::None;
        emit documentChanged();
        return false;
    }

    rebuildSidebarItems();
    bumpRevision();
    emit documentChanged();
    emit currentIndexChanged();
    emit zoomChanged();
    emit searchChanged();
    return true;
}

bool PreviewController::openPdfFile(const QString &path)
{
    constexpr qint64 kMaxPdfFileBytes = 512LL * 1024LL * 1024LL;
    const QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile()) {
        setError(tr("Could not open PDF document."));
        return false;
    }
    if (fi.size() > kMaxPdfFileBytes) {
        setError(tr("PDF file exceeds the 512 MiB safety limit."));
        return false;
    }

    QString err;
    {
        QMutexLocker lock(&m_mutex);
        m_cachedImage = QImage();
        if (!m_pdfBackend || !m_pdfBackend->open(path, err)) {
            setError(err.isEmpty() ? tr("Could not open PDF document.") : err);
            return false;
        }
    }

    m_demoMode = false;
    m_kind = DocumentKind::Pdf;
    m_siblingImages.clear();
    m_currentIndex = 0;
    m_rotation = 0;
    m_zoom = 1.0;
    m_fitToWindow = true;
    m_searchQuery.clear();
    m_searchMatches.clear();
    m_activeMatchIndex = -1;

    m_meta = DocumentMetadata{};
    m_meta.fileName = sanitizeText(fi.fileName());
    m_meta.filePath = sanitizeText(fi.absoluteFilePath(), 320);
    m_meta.folderDisplay = sanitizeText(fi.dir().dirName());
    m_meta.fileSizeBytes = fi.size();
    {
        QMutexLocker lock(&m_mutex);
        m_meta.pageCount = m_pdfBackend->pageCount();
        m_meta.pdfTitle = m_pdfBackend->title();
        m_meta.pdfAuthor = m_pdfBackend->author();
        m_meta.pdfVersion = m_pdfBackend->pdfVersion();
        m_meta.formatLabel = m_meta.pdfVersion.isEmpty() ? QStringLiteral("PDF") : m_meta.pdfVersion;
    }

    rebuildSidebarItems();
    bumpRevision();
    emit documentChanged();
    emit currentIndexChanged();
    emit zoomChanged();
    emit searchChanged();
    return true;
}

void PreviewController::loadDemoImage()
{
    clearError();
    {
        QMutexLocker lock(&m_mutex);
        if (m_pdfBackend)
            m_pdfBackend->close();
        m_cachedImage = QImage();
    }

    const auto items = demoGalleryItems();
    m_demoMode = true;
    m_kind = DocumentKind::Image;
    m_siblingImages.clear();
    m_currentIndex = 1; // sunset-coast.png
    m_rotation = 0;
    m_zoom = 1.0;
    m_fitToWindow = true;
    m_searchQuery.clear();
    m_searchMatches.clear();
    m_activeMatchIndex = -1;

    const auto &cur = items[m_currentIndex];
    m_meta = DocumentMetadata{};
    m_meta.fileName = cur.fileName;
    m_meta.filePath = QStringLiteral("~/Pictures/%1").arg(cur.fileName);
    m_meta.folderDisplay = QStringLiteral("~/Pictures");
    m_meta.formatLabel = cur.fileName.endsWith(QStringLiteral(".jpg")) ? QStringLiteral("JPEG") : QStringLiteral("PNG");
    m_meta.fileSizeBytes = cur.fakeFileSize;
    m_meta.pixelSize = cur.logicalSize;

    rebuildSidebarItems();
    bumpRevision();
    emit documentChanged();
    emit currentIndexChanged();
    emit zoomChanged();
    emit searchChanged();
}

void PreviewController::loadDemoPdf(bool withSampleSearch)
{
    clearError();
    {
        QMutexLocker lock(&m_mutex);
        if (m_pdfBackend)
            m_pdfBackend->close();
        m_cachedImage = QImage();
    }

    m_demoMode = true;
    m_kind = DocumentKind::Pdf;
    m_siblingImages.clear();
    m_currentIndex = 1; // Chapter 4: ZFS Storage & Boot Environments
    m_rotation = 0;
    m_zoom = 1.0;
    m_fitToWindow = true;
    m_searchQuery.clear();
    m_searchMatches.clear();
    m_activeMatchIndex = -1;

    m_meta = DocumentMetadata{};
    m_meta.fileName = QStringLiteral("freesbee-handbook.pdf");
    m_meta.filePath = QStringLiteral("~/Documents/freesbee-handbook.pdf");
    m_meta.folderDisplay = QStringLiteral("~/Documents");
    m_meta.formatLabel = QStringLiteral("PDF 1.7");
    m_meta.pdfVersion = QStringLiteral("PDF 1.7");
    m_meta.pdfTitle = QStringLiteral("Freesbee Desktop Handbook");
    m_meta.pdfAuthor = QStringLiteral("Freesbee Project");
    m_meta.fileSizeBytes = 1887436;
    m_meta.pageCount = demoPdfPageCount();

    rebuildSidebarItems();
    bumpRevision();
    emit documentChanged();
    emit currentIndexChanged();
    emit zoomChanged();

    if (withSampleSearch) {
        setSearchQuery(QStringLiteral("ZFS"));
        selectIndex(1);
    } else {
        emit searchChanged();
    }
}

void PreviewController::loadCurrentImageIntoCache()
{
    if (m_demoMode || m_kind != DocumentKind::Image)
        return;
    if (m_currentIndex < 0 || m_currentIndex >= m_siblingImages.size())
        return;

    const QString path = m_siblingImages[m_currentIndex];
    const ImageLoadResult res = loadImageSafely(path);
    if (!res.ok) {
        setError(res.error);
        QMutexLocker lock(&m_mutex);
        m_cachedImage = QImage();
        return;
    }

    const QFileInfo fi(path);
    m_meta = DocumentMetadata{};
    m_meta.fileName = sanitizeText(fi.fileName());
    m_meta.filePath = sanitizeText(fi.absoluteFilePath(), 320);
    QString folderName = fi.dir().dirName();
    if (fi.absolutePath() == QDir::homePath())
        folderName = QStringLiteral("~");
    else if (fi.absolutePath().startsWith(QDir::homePath() + QLatin1Char('/')))
        folderName = QStringLiteral("~/") + fi.absolutePath().mid(QDir::homePath().size() + 1);
    m_meta.folderDisplay = sanitizeText(folderName, 80);
    m_meta.formatLabel = res.format;
    m_meta.fileSizeBytes = fi.size();
    m_meta.pixelSize = res.originalSize;

    QMutexLocker lock(&m_mutex);
    m_cachedImage = res.image;
}

void PreviewController::rebuildSidebarItems()
{
    m_sidebarItems.clear();
    if (m_kind == DocumentKind::Image) {
        if (m_demoMode) {
            const auto items = demoGalleryItems();
            for (int i = 0; i < items.size(); ++i) {
                QVariantMap row;
                row.insert(QStringLiteral("index"), i);
                row.insert(QStringLiteral("label"), items[i].fileName);
                row.insert(QStringLiteral("thumbSource"),
                           QStringLiteral("image://preview/thumb/%1/%2").arg(m_revision).arg(i));
                m_sidebarItems.append(row);
            }
        } else {
            const int cap = qMin(m_siblingImages.size(), 200);
            for (int i = 0; i < cap; ++i) {
                QVariantMap row;
                row.insert(QStringLiteral("index"), i);
                row.insert(QStringLiteral("label"), sanitizeText(QFileInfo(m_siblingImages[i]).fileName(), 48));
                row.insert(QStringLiteral("thumbSource"),
                           QStringLiteral("image://preview/thumb/%1/%2").arg(m_revision).arg(i));
                m_sidebarItems.append(row);
            }
        }
    } else if (m_kind == DocumentKind::Pdf) {
        constexpr int kMaxSidebarPages = 500;
        const int cap = qMin(m_meta.pageCount, kMaxSidebarPages);
        for (int i = 0; i < cap; ++i) {
            QVariantMap row;
            row.insert(QStringLiteral("index"), i);
            row.insert(QStringLiteral("label"), tr("Page %1").arg(i + 1));
            row.insert(QStringLiteral("thumbSource"),
                       QStringLiteral("image://preview/thumb/%1/%2").arg(m_revision).arg(i));
            m_sidebarItems.append(row);
        }
    }
}

void PreviewController::bumpRevision()
{
    ++m_revision;
    // Update thumb URLs in sidebar items so cached thumbnails refresh on document switch.
    for (int i = 0; i < m_sidebarItems.size(); ++i) {
        QVariantMap row = m_sidebarItems[i].toMap();
        row.insert(QStringLiteral("thumbSource"),
                   QStringLiteral("image://preview/thumb/%1/%2").arg(m_revision).arg(i));
        m_sidebarItems[i] = row;
    }
    emit renderChanged();
}

void PreviewController::selectIndex(int index)
{
    const int count = itemCount();
    if (count <= 0)
        return;
    const int clamped = qBound(0, index, count - 1);
    if (clamped == m_currentIndex)
        return;

    m_currentIndex = clamped;
    if (m_kind == DocumentKind::Image) {
        m_rotation = 0;
        if (m_demoMode) {
            const auto items = demoGalleryItems();
            const auto &cur = items[m_currentIndex];
            m_meta.fileName = cur.fileName;
            m_meta.filePath = QStringLiteral("~/Pictures/%1").arg(cur.fileName);
            m_meta.formatLabel = cur.fileName.endsWith(QStringLiteral(".jpg"))
                ? QStringLiteral("JPEG") : QStringLiteral("PNG");
            m_meta.fileSizeBytes = cur.fakeFileSize;
            m_meta.pixelSize = cur.logicalSize;
        } else {
            loadCurrentImageIntoCache();
        }
        emit documentChanged();
    }

    ++m_revision;
    emit currentIndexChanged();
    emit renderChanged();
}

void PreviewController::goPrevious()
{
    if (canGoPrev())
        selectIndex(m_currentIndex - 1);
}

void PreviewController::goNext()
{
    if (canGoNext())
        selectIndex(m_currentIndex + 1);
}

void PreviewController::zoomIn()
{
    setZoom(nextZoomStep(m_zoom, true));
}

void PreviewController::zoomOut()
{
    setZoom(nextZoomStep(m_zoom, false));
}

void PreviewController::resetZoom()
{
    m_fitToWindow = false;
    m_zoom = 1.0;
    emit zoomChanged();
}

void PreviewController::rotateLeft()
{
    if (!hasDocument())
        return;
    m_rotation = (m_rotation + 270) % 360;
    ++m_revision;
    emit renderChanged();
}

void PreviewController::rotateRight()
{
    if (!hasDocument())
        return;
    m_rotation = (m_rotation + 90) % 360;
    ++m_revision;
    emit renderChanged();
}

void PreviewController::setSearchQuery(const QString &query)
{
    if (m_searchQuery == query)
        return;
    m_searchQuery = query;
    m_searchMatches.clear();
    m_activeMatchIndex = -1;

    if (m_kind == DocumentKind::Pdf && !query.trimmed().isEmpty()) {
        if (m_demoMode) {
            m_searchMatches = searchDemoPdf(query);
        } else {
            QMutexLocker lock(&m_mutex);
            if (m_pdfBackend)
                m_searchMatches = m_pdfBackend->search(query);
        }

        if (!m_searchMatches.isEmpty()) {
            // Prefer first match on current page if available.
            m_activeMatchIndex = 0;
            for (int i = 0; i < m_searchMatches.size(); ++i) {
                if (m_searchMatches[i].pageIndex == m_currentIndex) {
                    m_activeMatchIndex = i;
                    break;
                }
            }
            const int targetPage = m_searchMatches[m_activeMatchIndex].pageIndex;
            if (targetPage != m_currentIndex) {
                m_currentIndex = targetPage;
                emit currentIndexChanged();
            }
        }
    }

    ++m_revision;
    emit searchChanged();
    emit renderChanged();
}

void PreviewController::nextMatch()
{
    if (m_searchMatches.isEmpty())
        return;
    m_activeMatchIndex = (m_activeMatchIndex + 1) % m_searchMatches.size();
    const int targetPage = m_searchMatches[m_activeMatchIndex].pageIndex;
    if (targetPage != m_currentIndex) {
        m_currentIndex = targetPage;
        emit currentIndexChanged();
    }
    ++m_revision;
    emit searchChanged();
    emit renderChanged();
}

void PreviewController::previousMatch()
{
    if (m_searchMatches.isEmpty())
        return;
    m_activeMatchIndex = (m_activeMatchIndex - 1 + m_searchMatches.size()) % m_searchMatches.size();
    const int targetPage = m_searchMatches[m_activeMatchIndex].pageIndex;
    if (targetPage != m_currentIndex) {
        m_currentIndex = targetPage;
        emit currentIndexChanged();
    }
    ++m_revision;
    emit searchChanged();
    emit renderChanged();
}

void PreviewController::setError(const QString &message)
{
    m_errorMessage = message;
    emit errorMessageChanged();
}

void PreviewController::clearError()
{
    if (m_errorMessage.isEmpty())
        return;
    m_errorMessage.clear();
    emit errorMessageChanged();
}

void PreviewController::openExternalUrl(const QString &url)
{
    if (!isSafeExternalUrl(url))
        return;
    QDesktopServices::openUrl(QUrl(url, QUrl::StrictMode));
}

QImage PreviewController::renderMainImage(int index, const QSize &requestedSize)
{
    QMutexLocker lock(&m_mutex);
    if (m_kind == DocumentKind::Image) {
        QImage base;
        if (m_demoMode) {
            const QSize sz = requestedSize.isValid() ? requestedSize : QSize(1280, 820);
            base = renderDemoImage(index, sz);
        } else {
            base = m_cachedImage;
        }
        return applyRotation(base, m_rotation);
    }

    if (m_kind == DocumentKind::Pdf) {
        const QSize sz = requestedSize.isValid() ? requestedSize : QSize(1120, 1440);
        QImage pageImg;
        if (m_demoMode) {
            pageImg = renderDemoPdfPage(index, sz, m_searchMatches, m_activeMatchIndex);
        } else if (m_pdfBackend) {
            pageImg = m_pdfBackend->renderPage(index, sz, m_searchMatches, m_activeMatchIndex);
        }
        return applyRotation(pageImg, m_rotation);
    }

    return {};
}

QImage PreviewController::renderThumbnail(int index, const QSize &requestedSize)
{
    const QSize sz = requestedSize.isValid() ? requestedSize : QSize(220, 180);
    QMutexLocker lock(&m_mutex);

    if (m_kind == DocumentKind::Image) {
        if (m_demoMode)
            return renderDemoImage(index, sz);
        if (index >= 0 && index < m_siblingImages.size()) {
            const QString path = m_siblingImages[index];
            lock.unlock();
            return loadThumbnailSafely(path, sz);
        }
        return {};
    }

    if (m_kind == DocumentKind::Pdf) {
        if (m_demoMode)
            return renderDemoPdfPage(index, QSize(150, 194), {}, -1);
        if (m_pdfBackend)
            return m_pdfBackend->renderPage(index, QSize(180, 234), {}, -1);
    }

    return {};
}
