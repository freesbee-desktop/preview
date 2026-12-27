#include "preview_format.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QLocale>
#include <QSet>
#include <QUrl>
#include <algorithm>
#include <cmath>

namespace freesbee::preview {

namespace {

const QSet<QString> &imageExtensions()
{
    static const QSet<QString> exts = []() {
        QSet<QString> set;
        const QList<QByteArray> supported = QImageReader::supportedImageFormats();
        for (const QByteArray &fmt : supported) {
            const QString ext = QString::fromLatin1(fmt).toLower();
            if (ext == QStringLiteral("pdf"))
                continue;
            set.insert(ext);
        }
        if (set.contains(QStringLiteral("jpeg")))
            set.insert(QStringLiteral("jpg"));
        if (set.contains(QStringLiteral("tiff")))
            set.insert(QStringLiteral("tif"));
        if (set.contains(QStringLiteral("svg")))
            set.insert(QStringLiteral("svgz"));
        // Always allow core Qt built-in formats even before QGuiApplication initializes plugins.
        set.insert(QStringLiteral("png"));
        set.insert(QStringLiteral("jpg"));
        set.insert(QStringLiteral("jpeg"));
        set.insert(QStringLiteral("bmp"));
        set.insert(QStringLiteral("gif"));
        set.insert(QStringLiteral("svg"));
        return set;
    }();
    return exts;
}

} // namespace

// Numbers follow the default QLocale ("4.2 MiB" in English, "4,2 MiB" in
// Portuguese); the tests fix it to C.
QString formatFileSize(qint64 bytes)
{
    if (bytes <= 0)
        return QStringLiteral("0 B");

    constexpr double KiB = 1024.0;
    constexpr double MiB = KiB * 1024.0;
    constexpr double GiB = MiB * 1024.0;

    const double v = static_cast<double>(bytes);
    if (v >= GiB)
        return QLocale().toString(v / GiB, 'f', 2) + QStringLiteral(" GiB");
    if (v >= MiB)
        return QLocale().toString(v / MiB, 'f', 1) + QStringLiteral(" MiB");
    if (v >= KiB)
        return QLocale().toString(v / KiB, 'f', 0) + QStringLiteral(" KiB");
    return QLocale().toString(bytes) + QStringLiteral(" B");
}

QString sanitizeText(const QString &raw, int maxLength)
{
    QString out;
    out.reserve(qMin(raw.size(), maxLength));
    for (const QChar ch : raw) {
        if (out.size() >= maxLength)
            break;
        const ushort code = ch.unicode();
        if (code < 0x20 || code == 0x7F) {
            if (code == '\t' || code == '\n' || code == '\r')
                out.append(QLatin1Char(' '));
            continue;
        }
        // Strip bidirectional control characters.
        if ((code >= 0x202A && code <= 0x202E) || (code >= 0x2066 && code <= 0x2069))
            continue;
        out.append(ch);
    }
    return out.trimmed();
}

bool isPdfPath(const QString &path)
{
    const QFileInfo fi(path);
    if (fi.exists() && !fi.isFile())
        return false;
    if (fi.suffix().compare(QStringLiteral("pdf"), Qt::CaseInsensitive) == 0)
        return true;

    if (fi.exists() && fi.isFile()) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly)) {
            const QByteArray header = f.read(5);
            if (header == "%PDF-")
                return true;
        }
    }
    return false;
}

bool isSupportedImagePath(const QString &path)
{
    const QFileInfo fi(path);
    if (fi.exists() && !fi.isFile())
        return false;
    const QString ext = fi.suffix().toLower();
    if (imageExtensions().contains(ext))
        return true;

    if (!ext.isEmpty() || !fi.exists() || !fi.isFile())
        return false;

    // Extensionless regular files: sniff magic header safely.
    const QByteArray fmt = QImageReader::imageFormat(path);
    return !fmt.isEmpty() && fmt.toLower() != "pdf";
}

bool isSupportedPreviewPath(const QString &path)
{
    return isPdfPath(path) || isSupportedImagePath(path);
}

bool isSafeExternalUrl(const QString &url)
{
    if (url.isEmpty() || url.size() > 2048)
        return false;
    for (const QChar ch : url) {
        if (ch.unicode() <= 0x20 || ch.unicode() == 0x7F)
            return false;
    }
    const QUrl parsed(url, QUrl::StrictMode);
    if (!parsed.isValid())
        return false;
    if (parsed.scheme() != QStringLiteral("https"))
        return false;
    if (parsed.host().isEmpty() || !parsed.userInfo().isEmpty())
        return false;
    return true;
}

QString resolveLocalFilePath(const QString &input)
{
    const QString trimmed = input.trimmed();
    if (trimmed.isEmpty())
        return {};

    // Reject remote or non-local URI schemes (http, https, ftp, smb, javascript, etc.).
    if (trimmed.contains(QStringLiteral("://"))) {
        const QUrl url(trimmed);
        if (!url.isValid() || !url.isLocalFile())
            return {};
        // Reject remote UNC/host file:// URLs such as file://evil.host/share/img.png
        if (!url.host().isEmpty() && url.host().compare(QStringLiteral("localhost"), Qt::CaseInsensitive) != 0)
            return {};
        return url.toLocalFile();
    }

    if (trimmed.startsWith(QStringLiteral("javascript:"), Qt::CaseInsensitive) ||
        trimmed.startsWith(QStringLiteral("data:"), Qt::CaseInsensitive)) {
        return {};
    }

    return trimmed;
}

QStringList scanSiblingImages(const QString &imagePath, int maxCount)
{
    const QFileInfo fi(imagePath);
    const QDir dir = fi.absoluteDir();
    if (!dir.exists())
        return {fi.absoluteFilePath()};

    const QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::Readable, QDir::NoSort);
    QStringList images;
    images.reserve(qMin(entries.size(), maxCount));

    for (const QFileInfo &entry : entries) {
        if (images.size() >= maxCount)
            break;
        if (imageExtensions().contains(entry.suffix().toLower()))
            images.append(entry.absoluteFilePath());
    }

    const QString canonicalSelf = fi.absoluteFilePath();
    if (!images.contains(canonicalSelf))
        images.append(canonicalSelf);

    auto naturalLess = [](const QString &pathA, const QString &pathB) {
        const QString a = QFileInfo(pathA).fileName();
        const QString b = QFileInfo(pathB).fileName();
        qsizetype ia = 0;
        qsizetype ib = 0;
        while (ia < a.size() && ib < b.size()) {
            const QChar ca = a[ia];
            const QChar cb = b[ib];
            if (ca.isDigit() && cb.isDigit()) {
                qsizetype ja = ia;
                while (ja < a.size() && a[ja].isDigit()) ++ja;
                qsizetype jb = ib;
                while (jb < b.size() && b[jb].isDigit()) ++jb;

                const quint64 na = QStringView(a).mid(ia, ja - ia).toULongLong();
                const quint64 nb = QStringView(b).mid(ib, jb - ib).toULongLong();
                if (na != nb)
                    return na < nb;
                if ((ja - ia) != (jb - ib))
                    return (ja - ia) < (jb - ib);
                ia = ja;
                ib = jb;
            } else {
                const QChar la = ca.toLower();
                const QChar lb = cb.toLower();
                if (la != lb)
                    return la < lb;
                ++ia;
                ++ib;
            }
        }
        return a.size() < b.size();
    };
    std::sort(images.begin(), images.end(), naturalLess);

    return images;
}

double clampZoom(double zoom)
{
    if (!std::isfinite(zoom))
        return 1.0;
    return qBound(0.10, zoom, 8.0);
}

double nextZoomStep(double currentZoom, bool zoomIn)
{
    static const double steps[] = {
        0.10, 0.25, 0.33, 0.50, 0.67, 0.75, 0.90,
        1.00, 1.15, 1.25, 1.50, 1.75, 2.00, 2.50,
        3.00, 4.00, 6.00, 8.00
    };
    constexpr int count = static_cast<int>(sizeof(steps) / sizeof(steps[0]));

    if (zoomIn) {
        for (int i = 0; i < count; ++i) {
            if (steps[i] > currentZoom + 0.01)
                return steps[i];
        }
        return steps[count - 1];
    }

    for (int i = count - 1; i >= 0; --i) {
        if (steps[i] < currentZoom - 0.01)
            return steps[i];
    }
    return steps[0];
}

} // namespace freesbee::preview
