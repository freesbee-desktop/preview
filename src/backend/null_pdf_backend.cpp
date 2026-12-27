#include "backend/pdf_backend.h"

#include <QCoreApplication>

namespace freesbee::preview {

void paintSearchHighlights(QImage &, int, const QVector<SearchMatch> &, int) {}

namespace {

class NullPdfBackend final : public PdfBackend {
public:
    bool isAvailable() const override { return false; }

    bool open(const QString &, QString &errorOut) override
    {
        errorOut = QCoreApplication::translate("PreviewBackend", "PDF support is not enabled in this build.");
        return false;
    }

    void close() override {}
    int pageCount() const override { return 0; }
    QSizeF pagePointSize(int) const override { return QSizeF(595.0, 842.0); }
    QImage renderPage(int, const QSize &, const QVector<SearchMatch> &, int) override { return {}; }
    QVector<SearchMatch> search(const QString &) override { return {}; }
    QString title() const override { return {}; }
    QString author() const override { return {}; }
    QString pdfVersion() const override { return {}; }
};

} // namespace

std::unique_ptr<PdfBackend> createPdfBackend()
{
    return std::make_unique<NullPdfBackend>();
}

} // namespace freesbee::preview
