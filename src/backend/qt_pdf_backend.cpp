#include "backend/pdf_backend.h"
#include "preview_format.h"

#include <QCoreApplication>
#include <QPainter>
#include <QPdfDocument>
#include <QPdfDocumentRenderOptions>
#include <QPdfLink>
#include <QPdfSearchModel>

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

class QtPdfBackend final : public PdfBackend {
public:
    bool isAvailable() const override { return true; }

    bool open(const QString &path, QString &errorOut) override
    {
        close();
        const auto err = m_doc.load(path);
        if (err == QPdfDocument::Error::IncorrectPassword) {
            errorOut = QCoreApplication::translate("PreviewBackend", "Password-protected PDF files are not supported.");
            return false;
        }
        if (err != QPdfDocument::Error::None) {
            errorOut = QCoreApplication::translate("PreviewBackend", "Could not open PDF document.");
            return false;
        }
        return true;
    }

    void close() override
    {
        m_doc.close();
    }

    int pageCount() const override
    {
        return m_doc.status() == QPdfDocument::Status::Ready ? m_doc.pageCount() : 0;
    }

    QSizeF pagePointSize(int pageIndex) const override
    {
        if (m_doc.status() != QPdfDocument::Status::Ready || pageIndex < 0 || pageIndex >= m_doc.pageCount())
            return QSizeF(595.0, 842.0);
        return m_doc.pagePointSize(pageIndex);
    }

    QImage renderPage(int pageIndex,
                      const QSize &targetSize,
                      const QVector<SearchMatch> &highlights,
                      int activeMatchIndex) override
    {
        if (m_doc.status() != QPdfDocument::Status::Ready || pageIndex < 0 || pageIndex >= m_doc.pageCount())
            return {};

        const QSizeF pt = m_doc.pagePointSize(pageIndex);
        if (pt.width() <= 0.0 || pt.height() <= 0.0)
            return {};

        const QSize fit = pt.toSize().scaled(
            qBound(48, targetSize.width(), 4096),
            qBound(48, targetSize.height(), 4096),
            Qt::KeepAspectRatio);

        QPdfDocumentRenderOptions opts;
        QImage img = m_doc.render(pageIndex, fit, opts);
        paintSearchHighlights(img, pageIndex, highlights, activeMatchIndex);
        return img;
    }

    QVector<SearchMatch> search(const QString &query) override
    {
        QVector<SearchMatch> out;
        const QString needle = query.trimmed();
        if (m_doc.status() != QPdfDocument::Status::Ready || needle.isEmpty())
            return out;

        QPdfSearchModel model;
        model.setDocument(&m_doc);
        model.setSearchString(needle);

        constexpr int kMaxSearchPages = 2000;
        const int pages = qMin(m_doc.pageCount(), kMaxSearchPages);
        constexpr int kMaxMatches = 500;
        for (int p = 0; p < pages && out.size() < kMaxMatches; ++p) {
            const QSizeF pt = m_doc.pagePointSize(p);
            if (pt.width() <= 0.0 || pt.height() <= 0.0)
                continue;
            const QList<QPdfLink> links = model.resultsOnPage(p);
            for (const QPdfLink &link : links) {
                for (const QRectF &r : link.rectangles()) {
                    if (out.size() >= kMaxMatches)
                        break;
                    out.append({p, QRectF(r.x() / pt.width(), r.y() / pt.height(),
                                          r.width() / pt.width(), r.height() / pt.height())});
                }
            }
        }
        return out;
    }

    QString title() const override
    {
        return sanitizeText(m_doc.metaData(QPdfDocument::MetaDataField::Title).toString(), 160);
    }

    QString author() const override
    {
        return sanitizeText(m_doc.metaData(QPdfDocument::MetaDataField::Author).toString(), 160);
    }

    QString pdfVersion() const override
    {
        return QStringLiteral("PDF");
    }

private:
    QPdfDocument m_doc;
};

} // namespace

std::unique_ptr<PdfBackend> createPdfBackend()
{
    return std::make_unique<QtPdfBackend>();
}

} // namespace freesbee::preview
