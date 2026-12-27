#include "backend/demo_content.h"
#include "backend/image_loader.h"
#include "backend/pdf_backend.h"
#include "preview_format.h"

#include <QDir>
#include <QGuiApplication>
#include <QLocale>
#include <QTemporaryDir>
#include <cstdio>
#include <cstdlib>

using namespace freesbee::preview;

namespace {

int g_failures = 0;

void expect(bool cond, const char *msg)
{
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    }
}

void testFormattingAndZoom()
{
    expect(formatFileSize(0) == QStringLiteral("0 B"), "formatFileSize(0)");
    expect(formatFileSize(512) == QStringLiteral("512 B"), "formatFileSize(512)");
    expect(formatFileSize(4096) == QStringLiteral("4 KiB"), "formatFileSize(4 KiB)");
    expect(formatFileSize(4410000) == QStringLiteral("4.2 MiB"), "formatFileSize(4.2 MiB)");
    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    expect(formatFileSize(4410000) == QStringLiteral("4,2 MiB"), "formatFileSize in pt_BR");
    QLocale::setDefault(QLocale::c());

    expect(clampZoom(0.01) == 0.10, "clampZoom lower bound");
    expect(clampZoom(20.0) == 8.0, "clampZoom upper bound");
    expect(nextZoomStep(1.0, true) > 1.0, "nextZoomStep zoom in");
    expect(nextZoomStep(1.0, false) < 1.0, "nextZoomStep zoom out");

    const QString dirty = QStringLiteral("bad\x1B[31m\nfile\u202E.png\x07");
    const QString clean = sanitizeText(dirty);
    expect(!clean.contains(QLatin1Char('\x1B')), "sanitize strips ESC");
    expect(!clean.contains(QLatin1Char('\n')), "sanitize strips newline");
    expect(!clean.contains(QChar(0x202E)), "sanitize strips RLO bidi");

    expect(isSupportedImagePath(QStringLiteral("/tmp/photo.PNG")), "PNG supported");
    expect(isSupportedImagePath(QStringLiteral("/tmp/vector.svg")), "SVG supported");
    expect(isPdfPath(QStringLiteral("/tmp/handbook.pdf")), "PDF supported");
    expect(!isSupportedPreviewPath(QStringLiteral("/tmp/notes.txt")), "TXT rejected");
}

void testImageLoadRotationAndSiblings()
{
    QTemporaryDir tmp;
    expect(tmp.isValid(), "temp dir created");

    const QImage src = renderDemoImage(1, QSize(160, 100));
    const QString p1 = tmp.path() + QStringLiteral("/img2.png");
    const QString p2 = tmp.path() + QStringLiteral("/img10.png");
    const QString p3 = tmp.path() + QStringLiteral("/readme.txt");

    expect(src.save(p1, "PNG"), "save img2.png");
    expect(src.save(p2, "PNG"), "save img10.png");
    QFile txt(p3);
    expect(txt.open(QIODevice::WriteOnly), "create readme.txt");
    txt.write("hello");
    txt.close();

    const QStringList siblings = scanSiblingImages(p2);
    expect(siblings.size() == 2, "only images scanned as siblings");
    expect(siblings[0].endsWith(QStringLiteral("img2.png")), "natural sort puts img2 before img10");

    const ImageLoadResult loaded = loadImageSafely(p1);
    expect(loaded.ok, "loadImageSafely succeeds");
    expect(loaded.originalSize == QSize(160, 100), "original dimensions preserved");
    expect(loaded.format == QStringLiteral("PNG"), "format detected as PNG");

    const QImage rot90 = applyRotation(loaded.image, 90);
    expect(rot90.size() == QSize(100, 160), "90-degree rotation swaps width/height");

    const QImage thumb = loadThumbnailSafely(p1, QSize(64, 64));
    expect(!thumb.isNull() && thumb.width() <= 64 && thumb.height() <= 64, "thumbnail respects target box");
}

void testDemoContentAndPdfSearch()
{
    const auto gallery = demoGalleryItems();
    expect(gallery.size() == 4, "demo gallery has 4 items");

    const QImage demoImg = renderDemoImage(1, QSize(320, 200));
    expect(demoImg.size() == QSize(320, 200), "demo image renders cleanly");

    expect(demoPdfPageCount() == 3, "demo PDF has 3 pages");
    const auto matches = searchDemoPdf(QStringLiteral("ZFS"));
    expect(!matches.isEmpty(), "demo PDF search finds ZFS matches");
    expect(searchDemoPdf(QStringLiteral("nonexistent-xyz-token")).isEmpty(), "demo PDF search handles 0 matches");

    const QImage pageImg = renderDemoPdfPage(1, QSize(420, 540), matches, 0);
    expect(pageImg.size() == QSize(420, 540), "demo PDF page renders cleanly");
}

void testSecurityBoundaries()
{
    // 1. External URL validation (https-only, no userinfo, no control chars)
    expect(isSafeExternalUrl(QStringLiteral("https://github.com/freesbee-desktop/preview")), "allow valid https URL");
    expect(!isSafeExternalUrl(QStringLiteral("http://github.com/freesbee-desktop/preview")), "reject plain http URL");
    expect(!isSafeExternalUrl(QStringLiteral("file:///etc/passwd")), "reject file:// external URL");
    expect(!isSafeExternalUrl(QStringLiteral("javascript:alert(1)")), "reject javascript: URL");
    expect(!isSafeExternalUrl(QStringLiteral("data:text/html,<h1>x</h1>")), "reject data: URL");
    expect(!isSafeExternalUrl(QStringLiteral("https://user:pass@github.com/")), "reject userinfo in URL");
    expect(!isSafeExternalUrl(QStringLiteral("https://")), "reject empty host URL");
    expect(!isSafeExternalUrl(QStringLiteral("https://github.com/\nfoo")), "reject control char in URL");

    // 2. Local path / drag-and-drop URI validation
    expect(resolveLocalFilePath(QStringLiteral("/tmp/photo.png")) == QStringLiteral("/tmp/photo.png"), "allow local path");
    expect(resolveLocalFilePath(QStringLiteral("file:///tmp/photo.png")) == QStringLiteral("/tmp/photo.png"), "allow file:// local path");
    expect(resolveLocalFilePath(QStringLiteral("https://evil.example/a.png")).isEmpty(), "reject https:// drop");
    expect(resolveLocalFilePath(QStringLiteral("ftp://evil.example/a.pdf")).isEmpty(), "reject ftp:// drop");
    expect(resolveLocalFilePath(QStringLiteral("smb://host/share/a.png")).isEmpty(), "reject smb:// drop");
    expect(resolveLocalFilePath(QStringLiteral("file://remote.host/share/a.png")).isEmpty(), "reject remote host file:// URL");
    expect(resolveLocalFilePath(QStringLiteral("javascript:alert(1)")).isEmpty(), "reject javascript: path");

    // 3. Regular-file checks & corrupt payload resilience
    QTemporaryDir tmp;
    expect(tmp.isValid(), "security temp dir created");

    expect(!isPdfPath(tmp.path()), "directory rejected by isPdfPath");
    expect(!isPdfPath(QStringLiteral("/dev/null")), "special device rejected by isPdfPath");
    expect(!loadImageSafely(tmp.path()).ok, "directory rejected by loadImageSafely");
    expect(!loadImageSafely(QStringLiteral("/dev/null")).ok, "special device rejected by loadImageSafely");

    const QString corruptPng = tmp.path() + QStringLiteral("/corrupt.png");
    {
        QFile f(corruptPng);
        expect(f.open(QIODevice::WriteOnly), "create corrupt.png");
        f.write("\x89PNG\r\n\x1a\n\x00\x00\x00\x0dIHDR\xff\xff\xff\xff");
    }
    expect(!loadImageSafely(corruptPng).ok, "corrupt PNG fails cleanly without crashing");
    expect(loadThumbnailSafely(corruptPng, QSize(64, 64)).isNull(), "corrupt thumbnail returns null cleanly");

    const QString bogusPdf = tmp.path() + QStringLiteral("/bogus.pdf");
    {
        QFile f(bogusPdf);
        expect(f.open(QIODevice::WriteOnly), "create bogus.pdf");
        f.write("not actually a pdf");
    }
    auto pdfBackend = createPdfBackend();
    if (pdfBackend && pdfBackend->isAvailable()) {
        QString pdfErr;
        expect(!pdfBackend->open(bogusPdf, pdfErr), "corrupt PDF rejected cleanly");
    }

    // Magic-header PDF detection without extension
    const QString extlessPdf = tmp.path() + QStringLiteral("/document_no_ext");
    {
        QFile f(extlessPdf);
        expect(f.open(QIODevice::WriteOnly), "create extensionless PDF header");
        f.write("%PDF-1.7\n%test\n");
    }
    expect(isPdfPath(extlessPdf), "extensionless %PDF- file detected safely");

    // 4. Bounded sibling directory scan
    const QImage tiny = renderDemoImage(0, QSize(32, 32));
    for (int i = 0; i < 6; ++i)
        expect(tiny.save(tmp.path() + QStringLiteral("/pic_%1.png").arg(i), "PNG"), "save pic");
    const QStringList capped = scanSiblingImages(tmp.path() + QStringLiteral("/pic_0.png"), 3);
    expect(capped.size() <= 4, "scanSiblingImages enforces maxCount bound");

    // 5. BiDi / control character sanitization
    const QString spoofingName = QStringLiteral("invoice\u202Egnp.exe\x00\x1B[31m");
    const QString sanitized = sanitizeText(spoofingName);
    expect(!sanitized.contains(QChar(0x202E)), "sanitize strips BiDi RLO spoofing");
    expect(!sanitized.contains(QLatin1Char('\x1B')), "sanitize strips ANSI escape");
    expect(sanitizeText(QString(400, QLatin1Char('x')), 64).size() == 64, "sanitize enforces max length");
}

} // namespace

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    QLocale::setDefault(QLocale::c());

    testFormattingAndZoom();
    testImageLoadRotationAndSiblings();
    testDemoContentAndPdfSearch();
    testSecurityBoundaries();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d test(s) failed.\n", g_failures);
        return EXIT_FAILURE;
    }
    std::printf("All preview_core tests passed.\n");
    return EXIT_SUCCESS;
}
