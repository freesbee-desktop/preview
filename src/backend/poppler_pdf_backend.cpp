#include "backend/pdf_backend.h"
#include "preview_format.h"

#include <QCoreApplication>
#include <QPainter>
#include <poppler-qt6.h>

namespace freesbee::preview {

void paintSearchHighlights(QImage &pageImage,
                           int pageIndex,
                           const QVector<SearchMatch> &highlights,
                           int activeMatchIndex)
{
    if (pageImage.isNull() || highlights.isEmpty())
        return;

    QPainter p(&pageImage);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);

    const qreal w = static_cast<qreal>(pageImage.width());
    const qreal h = static_cast<qreal>(pageImage.height());
    for (int i = 0; i < highlights.size(); ++i) {
        if (highlights[i].pageIndex != pageIndex)
            continue;
        const QRectF &nr = highlights[i].normalizedRect;
        const QRectF px(nr.x() * w, nr.y() * h, nr.width() * w, nr.height() * h);
        const bool isActive = (i == activeMatchIndex);
        p.setBrush(isActive ? QColor(245, 183, 0, 140) : QColor(245, 183, 0, 75));
        p.drawRoundedRect(px.adjusted(-2, -1, 2, 1), 3, 3);
    }
}

namespace {

class PopplerPdfBackend final : public PdfBackend {
public:
    bool isAvailable() const override { return true; }

    bool open(const QString &path, QString &errorOut) override
    {
        close();
        m_doc = Poppler::Document::load(path);
        if (!m_doc) {
            errorOut = QCoreApplication::translate("PreviewBackend", "Could not open PDF document.");
            return false;
        }
        if (m_doc->isLocked()) {
            m_doc.reset();
            errorOut = QCoreApplication::translate("PreviewBackend", "Password-protected PDF files are not supported.");
            return false;
        }
        m_doc->setRenderHint(Poppler::Document::Antialiasing, true);
        m_doc->setRenderHint(Poppler::Document::TextAntialiasing, true);
        return true;
    }

    void close() override
    {
        m_doc.reset();
    }

    int pageCount() const override
    {
        return m_doc ? m_doc->numPages() : 0;
    }

    QSizeF pagePointSize(int pageIndex) const override
    {
        if (!m_doc || pageIndex < 0 || pageIndex >= m_doc->numPages())
            return QSizeF(595.0, 842.0);
        auto page = m_doc->page(pageIndex);
        return page ? page->pageSizeF() : QSizeF(595.0, 842.0);
    }

    QImage renderPage(int pageIndex,
                      const QSize &targetSize,
                      const QVector<SearchMatch> &highlights,
                      int activeMatchIndex) override
    {
        if (!m_doc || pageIndex < 0 || pageIndex >= m_doc->numPages())
            return {};
        auto page = m_doc->page(pageIndex);
        if (!page)
            return {};

        const QSizeF pt = page->pageSizeF();
        if (pt.width() <= 0.0 || pt.height() <= 0.0)
            return {};

        const int clampedW = qBound(48, targetSize.width(), 4096);
        const int clampedH = qBound(48, targetSize.height(), 4096);
        const double dpiX = (static_cast<double>(clampedW) / pt.width()) * 72.0;
        const double dpiY = (static_cast<double>(clampedH) / pt.height()) * 72.0;
        const double dpi = qBound(18.0, qMin(dpiX, dpiY), 400.0);

        QImage img = page->renderToImage(dpi, dpi);
        paintSearchHighlights(img, pageIndex, highlights, activeMatchIndex);
        return img;
    }

    QVector<SearchMatch> search(const QString &query) override
    {
        QVector<SearchMatch> out;
        const QString needle = query.trimmed();
        if (!m_doc || needle.isEmpty())
            return out;

        constexpr int kMaxSearchPages = 2000;
        const int pages = qMin(m_doc->numPages(), kMaxSearchPages);
        constexpr int kMaxMatches = 500;
        for (int p = 0; p < pages && out.size() < kMaxMatches; ++p) {
            auto page = m_doc->page(p);
            if (!page)
                continue;
            const QSizeF pt = page->pageSizeF();
            if (pt.width() <= 0.0 || pt.height() <= 0.0)
                continue;
            const auto rects = page->search(needle, Poppler::Page::IgnoreCase);
            for (const QRectF &r : rects) {
                if (out.size() >= kMaxMatches)
                    break;
                out.append({p, QRectF(r.x() / pt.width(), r.y() / pt.height(),
                                      r.width() / pt.width(), r.height() / pt.height())});
            }
        }
        return out;
    }

    QString title() const override
    {
        return m_doc ? sanitizeText(m_doc->info(QStringLiteral("Title")), 160) : QString();
    }

    QString author() const override
    {
        return m_doc ? sanitizeText(m_doc->info(QStringLiteral("Author")), 160) : QString();
    }

    QString pdfVersion() const override
    {
        if (!m_doc)
            return {};
        const auto ver = m_doc->getPdfVersion();
        return QStringLiteral("PDF %1.%2").arg(ver.major).arg(ver.minor);
    }

private:
    std::unique_ptr<Poppler::Document> m_doc;
};

} // namespace

std::unique_ptr<PdfBackend> createPdfBackend()
{
    return std::make_unique<PopplerPdfBackend>();
}

} // namespace freesbee::preview
