#pragma once

#include "backend/pdf_backend.h"
#include "preview_types.h"

#include <QImage>
#include <QMutex>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <memory>

class PreviewController final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by main.cpp")

    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool startDark READ startDark CONSTANT)
    Q_PROPERTY(bool demoMode READ demoMode NOTIFY documentChanged)
    Q_PROPERTY(bool hasDocument READ hasDocument NOTIFY documentChanged)
    Q_PROPERTY(bool isImage READ isImage NOTIFY documentChanged)
    Q_PROPERTY(bool isPdf READ isPdf NOTIFY documentChanged)
    Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY documentChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(QString lastFolder READ lastFolder NOTIFY documentChanged)

    // Navigation & sidebar
    Q_PROPERTY(int itemCount READ itemCount NOTIFY documentChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(bool canGoPrev READ canGoPrev NOTIFY currentIndexChanged)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY currentIndexChanged)
    Q_PROPERTY(QVariantList sidebarItems READ sidebarItems NOTIFY documentChanged)
    Q_PROPERTY(QString mainImageSource READ mainImageSource NOTIFY renderChanged)
    Q_PROPERTY(int contentPixelWidth READ contentPixelWidth NOTIFY renderChanged)
    Q_PROPERTY(int contentPixelHeight READ contentPixelHeight NOTIFY renderChanged)

    // View controls
    Q_PROPERTY(double zoom READ zoom WRITE setZoom NOTIFY zoomChanged)
    Q_PROPERTY(QString zoomText READ zoomText NOTIFY zoomChanged)
    Q_PROPERTY(bool fitToWindow READ fitToWindow WRITE setFitToWindow NOTIFY zoomChanged)
    Q_PROPERTY(int rotation READ rotation NOTIFY renderChanged)

    // Metadata / Status bar
    Q_PROPERTY(QString statusLeft READ statusLeft NOTIFY documentChanged)
    Q_PROPERTY(QString statusRight READ statusRight NOTIFY currentIndexChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY documentChanged)
    Q_PROPERTY(QString filePath READ filePath NOTIFY documentChanged)
    Q_PROPERTY(QString formatLabel READ formatLabel NOTIFY documentChanged)
    Q_PROPERTY(QString fileSizeText READ fileSizeText NOTIFY documentChanged)
    Q_PROPERTY(QString dimensionsText READ dimensionsText NOTIFY documentChanged)
    Q_PROPERTY(QString pdfTitle READ pdfTitle NOTIFY documentChanged)
    Q_PROPERTY(QString pdfAuthor READ pdfAuthor NOTIFY documentChanged)

    // PDF text search
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchChanged)
    Q_PROPERTY(int searchMatchCount READ searchMatchCount NOTIFY searchChanged)
    Q_PROPERTY(int activeMatchIndex READ activeMatchIndex NOTIFY searchChanged)
    Q_PROPERTY(QString searchStatusText READ searchStatusText NOTIFY searchChanged)

public:
    explicit PreviewController(bool startDark, QObject *parent = nullptr);

    QString appVersion() const;
    bool startDark() const { return m_startDark; }
    bool demoMode() const { return m_demoMode; }
    bool hasDocument() const { return m_kind != freesbee::preview::DocumentKind::None; }
    bool isImage() const { return m_kind == freesbee::preview::DocumentKind::Image; }
    bool isPdf() const { return m_kind == freesbee::preview::DocumentKind::Pdf; }
    QString windowTitle() const;
    QString errorMessage() const { return m_errorMessage; }
    QString lastFolder() const { return m_lastFolder; }

    int itemCount() const;
    int currentIndex() const { return m_currentIndex; }
    bool canGoPrev() const { return m_currentIndex > 0; }
    bool canGoNext() const { return m_currentIndex + 1 < itemCount(); }
    QVariantList sidebarItems() const { return m_sidebarItems; }
    QString mainImageSource() const;
    int contentPixelWidth() const;
    int contentPixelHeight() const;

    double zoom() const { return m_zoom; }
    void setZoom(double zoom);
    QString zoomText() const;
    bool fitToWindow() const { return m_fitToWindow; }
    void setFitToWindow(bool fit);
    int rotation() const { return m_rotation; }

    QString statusLeft() const;
    QString statusRight() const;
    QString fileName() const { return m_meta.fileName; }
    QString filePath() const { return m_meta.filePath; }
    QString formatLabel() const { return m_meta.formatLabel; }
    QString fileSizeText() const;
    QString dimensionsText() const;
    QString pdfTitle() const { return m_meta.pdfTitle; }
    QString pdfAuthor() const { return m_meta.pdfAuthor; }

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &query);
    int searchMatchCount() const { return m_searchMatches.size(); }
    int activeMatchIndex() const { return m_activeMatchIndex; }
    QString searchStatusText() const;

    Q_INVOKABLE bool openFile(const QString &path);
    Q_INVOKABLE void loadDemoImage();
    Q_INVOKABLE void loadDemoPdf(bool withSampleSearch = false);
    Q_INVOKABLE void selectIndex(int index);
    Q_INVOKABLE void goPrevious();
    Q_INVOKABLE void goNext();
    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void resetZoom();
    Q_INVOKABLE void rotateLeft();
    Q_INVOKABLE void rotateRight();
    Q_INVOKABLE void nextMatch();
    Q_INVOKABLE void previousMatch();
    Q_INVOKABLE void clearError();
    Q_INVOKABLE void openExternalUrl(const QString &url);

    // Called from PreviewImageProvider (may be invoked on Qt's image thread).
    QImage renderMainImage(int index, const QSize &requestedSize);
    QImage renderThumbnail(int index, const QSize &requestedSize);

signals:
    void documentChanged();
    void currentIndexChanged();
    void renderChanged();
    void zoomChanged();
    void searchChanged();
    void errorMessageChanged();

private:
    bool openImageFile(const QString &path);
    bool openPdfFile(const QString &path);
    void loadCurrentImageIntoCache();
    void rebuildSidebarItems();
    void bumpRevision();
    void setError(const QString &message);

    bool m_startDark = false;
    bool m_demoMode = false;
    freesbee::preview::DocumentKind m_kind = freesbee::preview::DocumentKind::None;
    freesbee::preview::DocumentMetadata m_meta;
    QString m_lastFolder;
    QString m_errorMessage;

    QStringList m_siblingImages;
    int m_currentIndex = 0;
    int m_revision = 1;
    int m_rotation = 0;
    double m_zoom = 1.0;
    bool m_fitToWindow = true;

    QVariantList m_sidebarItems;

    QString m_searchQuery;
    QVector<freesbee::preview::SearchMatch> m_searchMatches;
    int m_activeMatchIndex = -1;

    mutable QMutex m_mutex;
    QImage m_cachedImage;
    std::unique_ptr<freesbee::preview::PdfBackend> m_pdfBackend;
};
