#include "backend/demo_content.h"

#include <QFont>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>


namespace {

// The demo pages are drawn on 96 dpi images; the text search matches are
// measured on (the heading and body, at the reference width) is laid out
// at that width and scaled, so the matches land on the words at any zoom.
constexpr int kDotsPerMeter96 = 3780;

void setPixelSizeF(QFont &font, qreal px)
{
    font.setPointSizeF(px * 72.0 / 96.0);
    // Hinting rounds each glyph's advance to whole pixels, which adds up
    // along a line at small sizes; without it advances stay fractional.
    font.setHintingPreference(QFont::PreferNoHinting);
}

const QImage &referenceDevice()
{
    static const QImage device = [] {
        QImage image(1, 1, QImage::Format_ARGB32_Premultiplied);
        image.setDotsPerMeterX(kDotsPerMeter96);
        image.setDotsPerMeterY(kDotsPerMeter96);
        return image;
    }();
    return device;
}

} // namespace

namespace freesbee::preview {

QVector<DemoImageInfo> demoGalleryItems()
{
    return {
        {QStringLiteral("fjord-morning.png"), QStringLiteral("fjord"), QSize(3840, 2160), 3820000},
        {QStringLiteral("sunset-coast.png"),  QStringLiteral("sunset"), QSize(3840, 2160), 4410000},
        {QStringLiteral("dusk-ridge.jpg"),    QStringLiteral("dusk"), QSize(2560, 1600), 2180000},
        {QStringLiteral("harbor-map.png"),    QStringLiteral("harbor"), QSize(2880, 1800), 1960000},
    };
}

QImage renderDemoImage(int index, const QSize &size)
{
    const auto items = demoGalleryItems();
    const int safeIdx = (index >= 0 && index < items.size()) ? index : 1;
    const QString &pal = items[safeIdx].palette;

    const int w = qBound(64, size.width(), 2048);
    const int h = qBound(48, size.height(), 1536);

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor cTop(22, 46, 78);
    QColor cMid(66, 98, 134);
    QColor cHor(232, 168, 92);
    QColor sunCol(245, 198, 72);
    QColor m1(24, 42, 66);
    QColor m2(16, 30, 48);
    QColor seaTop(25, 50, 76);
    QColor seaBot(13, 27, 44);

    if (pal == QStringLiteral("fjord")) {
        cTop = QColor(32, 68, 104);
        cMid = QColor(98, 148, 186);
        cHor = QColor(206, 224, 236);
        sunCol = QColor(255, 244, 206);
        m1 = QColor(40, 62, 82);
        m2 = QColor(26, 46, 62);
        seaTop = QColor(34, 68, 96);
        seaBot = QColor(18, 40, 58);
    } else if (pal == QStringLiteral("dusk")) {
        cTop = QColor(38, 48, 82);
        cMid = QColor(96, 82, 124);
        cHor = QColor(218, 146, 124);
        sunCol = QColor(250, 214, 130);
        m1 = QColor(38, 36, 58);
        m2 = QColor(22, 24, 40);
        seaTop = QColor(32, 40, 66);
        seaBot = QColor(16, 20, 36);
    } else if (pal == QStringLiteral("harbor")) {
        cTop = QColor(20, 40, 61);
        cMid = QColor(44, 86, 120);
        cHor = QColor(124, 186, 206);
        sunCol = QColor(245, 183, 0);
        m1 = QColor(28, 52, 74);
        m2 = QColor(18, 34, 52);
        seaTop = QColor(24, 58, 82);
        seaBot = QColor(12, 30, 46);
    }

    const qreal horizon = h * 0.64;

    QLinearGradient skyGrad(0, 0, 0, horizon);
    skyGrad.setColorAt(0.0, cTop);
    skyGrad.setColorAt(0.55, cMid);
    skyGrad.setColorAt(1.0, cHor);
    p.fillRect(QRectF(0, 0, w, horizon), skyGrad);

    QLinearGradient seaGrad(0, horizon, 0, h);
    seaGrad.setColorAt(0.0, seaTop);
    seaGrad.setColorAt(1.0, seaBot);
    p.fillRect(QRectF(0, horizon, w, h - horizon), seaGrad);

    // Sun glow + disc
    const qreal sx = w * 0.68;
    const qreal sy = h * 0.40;
    const qreal sr = qMax<qreal>(6.0, qMin(w, h) * 0.085);

    QRadialGradient glow(sx, sy, sr * 2.5);
    QColor glowIn = sunCol;
    glowIn.setAlpha(105);
    QColor glowOut = sunCol;
    glowOut.setAlpha(0);
    glow.setColorAt(0.0, glowIn);
    glow.setColorAt(1.0, glowOut);
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(QPointF(sx, sy), sr * 2.5, sr * 2.5);

    p.setBrush(sunCol);
    p.drawEllipse(QPointF(sx, sy), sr, sr);

    // Far mountains
    QPainterPath farM;
    farM.moveTo(0, horizon);
    farM.lineTo(w * 0.14, h * 0.44);
    farM.lineTo(w * 0.30, h * 0.54);
    farM.lineTo(w * 0.48, h * 0.39);
    farM.lineTo(w * 0.65, h * 0.53);
    farM.lineTo(w * 0.84, h * 0.46);
    farM.lineTo(w, h * 0.55);
    farM.lineTo(w, horizon);
    farM.closeSubpath();
    p.fillPath(farM, m1);

    // Near ridge
    QPainterPath nearM;
    nearM.moveTo(0, horizon);
    nearM.lineTo(w * 0.20, h * 0.52);
    nearM.lineTo(w * 0.38, h * 0.60);
    nearM.lineTo(w * 0.58, h * 0.50);
    nearM.lineTo(w * 0.78, h * 0.58);
    nearM.lineTo(w, h * 0.54);
    nearM.lineTo(w, horizon);
    nearM.closeSubpath();
    p.fillPath(nearM, m2);

    // Reflection shimmer on water
    for (int i = 0; i < 6; ++i) {
        const qreal ry = horizon + (h - horizon) * (0.08 + i * 0.13);
        const qreal rw = sr * (1.8 - i * 0.22);
        const qreal rh = qMax<qreal>(2.0, h / 95.0);
        QColor shim = sunCol;
        shim.setAlpha(qMax(25, 145 - i * 20));
        p.setBrush(shim);
        p.drawRoundedRect(QRectF(sx - rw, ry, rw * 2.0, rh), rh / 2.0, rh / 2.0);
    }

    return img;
}

namespace {

struct DemoPdfPageData {
    QString kicker;
    QString heading;
    QStringList lines;
    QStringList codeLines;
};

const QVector<DemoPdfPageData> &demoPdfPages()
{
    static const QVector<DemoPdfPageData> pages = {
        {
            QStringLiteral("FREESBEE HANDBOOK — CHAPTER 1"),
            QStringLiteral("Welcome to the Freesbee Desktop"),
            {
                QStringLiteral("Freesbee is a focused desktop environment built for FreeBSD 15.1."),
                QStringLiteral("Core utilities share a unified Qt 6 and Mahina interface with native"),
                QStringLiteral("support for light and dark themes, keyboard shortcuts, and F1 Help."),
                QStringLiteral(""),
                QStringLiteral("1. Included Desktop Applications"),
                QStringLiteral("File Manager, Settings, Packages, Text Editor, Terminal, Preview,"),
                QStringLiteral("System Monitor, Calculator, Screenshot, and Weather ship ready to use."),
                QStringLiteral(""),
                QStringLiteral("2. Built on FreeBSD"),
                QStringLiteral("Every system tool reads kernel metrics and ZFS state directly without"),
                QStringLiteral("fragile shell wrappers or unnecessary background daemons."),
            },
            {
                QStringLiteral("$ freebsd-version -kru"),
                QStringLiteral("15.1-RELEASE"),
            }
        },
        {
            QStringLiteral("FREESBEE HANDBOOK — CHAPTER 4"),
            QStringLiteral("ZFS Storage & Boot Environments"),
            {
                QStringLiteral("Freesbee runs natively on FreeBSD 15.1 with OpenZFS as its default"),
                QStringLiteral("root file system. Snapshots and boot environments allow safe"),
                QStringLiteral("system upgrades with instant rollback directly from the boot menu."),
                QStringLiteral(""),
                QStringLiteral("1. Inspecting ZFS ARC Memory Usage"),
                QStringLiteral("Open System Monitor to view ZFS ARC cache separately from active"),
                QStringLiteral("application memory and wired kernel pages. ARC dynamically shrinks"),
                QStringLiteral("when desktop applications request additional RAM."),
                QStringLiteral(""),
                QStringLiteral("2. Creating a Boot Environment"),
                QStringLiteral("Before major package upgrades, create a named snapshot using bectl"),
                QStringLiteral("so you can revert cleanly if a driver or configuration changes."),
            },
            {
                QStringLiteral("$ bectl create pre-upgrade"),
                QStringLiteral("$ pkg upgrade"),
            }
        },
        {
            QStringLiteral("FREESBEE HANDBOOK — CHAPTER 7"),
            QStringLiteral("Jails & Isolated Services"),
            {
                QStringLiteral("FreeBSD Jails provide lightweight OS-level isolation for databases,"),
                QStringLiteral("web servers, and build environments without virtual machine overhead."),
                QStringLiteral(""),
                QStringLiteral("1. Monitoring Jailed Processes"),
                QStringLiteral("In System Monitor, processes inside a jail show their jail name and"),
                QStringLiteral("JID next to CPU and memory usage so host and jailed workloads stay clear."),
                QStringLiteral(""),
                QStringLiteral("2. ZFS Datasets per Jail"),
                QStringLiteral("Assign each jail its own ZFS dataset for independent snapshots and"),
                QStringLiteral("clean quota enforcement."),
            },
            {
                QStringLiteral("$ jls -v"),
                QStringLiteral("$ zfs list -o name,used,avail,mountpoint"),
            }
        }
    };
    return pages;
}

} // namespace

int demoPdfPageCount()
{
    return demoPdfPages().size();
}

QVector<SearchMatch> searchDemoPdf(const QString &query)
{
    const QString needle = query.trimmed();
    if (needle.isEmpty())
        return {};

    // Where a match sits, measured with the fonts renderDemoPdfPage draws
    // the page with, at its reference width (560 px, sc = 1); fonts scale
    // with the page, so the fractions hold at any size.
    constexpr qreal kRefWidth = 560.0;
    constexpr qreal kMargin = 44.0;
    QFont titleFont(QStringLiteral("Inter Variable"));
    setPixelSizeF(titleFont, 22.0);
    titleFont.setWeight(QFont::Bold);
    QFont headFont(QStringLiteral("Inter Variable"));
    setPixelSizeF(headFont, 13.5);
    headFont.setWeight(QFont::DemiBold);
    QFont bodyFont(QStringLiteral("Inter Variable"));
    setPixelSizeF(bodyFont, 12.0);
    const auto span = [&](const QFont &font, const QString &text, int pos) {
        const QFontMetricsF fm(font, &referenceDevice());
        const qreal x = (kMargin + fm.horizontalAdvance(text.left(pos))) / kRefWidth;
        const qreal w = fm.horizontalAdvance(text.mid(pos, needle.size())) / kRefWidth;
        const qreal pad = 2.0 / kRefWidth;
        return qMakePair(x - pad, w + 2 * pad);
    };

    QVector<SearchMatch> matches;
    const auto &pages = demoPdfPages();
    for (int pIdx = 0; pIdx < pages.size(); ++pIdx) {
        const auto &pg = pages[pIdx];
        int hpos = pg.heading.indexOf(needle, 0, Qt::CaseInsensitive);
        while (hpos >= 0) {
            const auto [hx, hw] = span(titleFont, pg.heading, hpos);
            matches.append({pIdx, QRectF(hx, 0.103, hw, 0.040)});
            hpos = pg.heading.indexOf(needle, hpos + needle.size(), Qt::CaseInsensitive);
        }
        qreal y = 0.21;
        for (const QString &line : pg.lines) {
            if (line.isEmpty()) {
                y += 0.022;
                continue;
            }
            const bool isSub = line.startsWith(QStringLiteral("1.")) || line.startsWith(QStringLiteral("2."));
            int pos = line.indexOf(needle, 0, Qt::CaseInsensitive);
            while (pos >= 0) {
                const auto [x, w] = span(isSub ? headFont : bodyFont, line, pos);
                matches.append({pIdx, QRectF(x, y - 0.004, w, 0.032)});
                pos = line.indexOf(needle, pos + needle.size(), Qt::CaseInsensitive);
            }
            y += 0.036;
        }
    }
    return matches;
}

QImage renderDemoPdfPage(int pageIndex, const QSize &size, const QVector<SearchMatch> &highlights, int activeMatchIndex)
{
    const auto &pages = demoPdfPages();
    const int idx = qBound(0, pageIndex, pages.size() - 1);
    const auto &pg = pages[idx];

    const int w = qBound(64, size.width(), 2048);
    const int h = qBound(80, size.height(), 2600);
    const qreal sc = static_cast<qreal>(w) / 560.0;

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.setDotsPerMeterX(kDotsPerMeter96);
    img.setDotsPerMeterY(kDotsPerMeter96);
    img.fill(QColor(252, 252, 250));

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    // Top Freesbee navy bar
    p.fillRect(QRectF(44 * sc, 34 * sc, w - 88 * sc, qMax<qreal>(2.0, 4 * sc)), QColor(20, 40, 61));

    if (w < 190) {
        // Compact thumbnail representation
        p.fillRect(QRectF(44 * sc, 64 * sc, w - 130 * sc, qMax<qreal>(3.0, 14 * sc)), QColor(20, 40, 61, 210));
        for (int r = 0; r < 9; ++r) {
            const qreal rw = (r % 3 == 2) ? (w - 170 * sc) : (w - 88 * sc);
            p.fillRect(QRectF(44 * sc, (108 + r * 30) * sc, qMax<qreal>(12.0, rw), qMax<qreal>(2.0, 9 * sc)),
                       QColor(148, 163, 184, 175));
        }
        p.fillRect(QRectF(44 * sc, 410 * sc, w - 88 * sc, 64 * sc), QColor(226, 232, 240));
        return img;
    }

    // Search highlights behind text
    for (int i = 0; i < highlights.size(); ++i) {
        if (highlights[i].pageIndex != idx)
            continue;
        const QRectF &nr = highlights[i].normalizedRect;
        const QRectF px(nr.x() * w, nr.y() * h, nr.width() * w, nr.height() * h);
        const bool isActive = (i == activeMatchIndex);
        p.setPen(Qt::NoPen);
        p.setBrush(isActive ? QColor(245, 183, 0, 195) : QColor(245, 183, 0, 95));
        p.drawRoundedRect(px, 3 * sc, 3 * sc);
    }

    QFont monoFont(QStringLiteral("JetBrains Mono"));
    setPixelSizeF(monoFont, qMax<qreal>(8, 10.5 * sc));
    monoFont.setWeight(QFont::DemiBold);
    p.setFont(monoFont);
    p.setPen(QColor(100, 116, 139));
    p.drawText(QRectF(44 * sc, 52 * sc, w - 88 * sc, 18 * sc), Qt::AlignLeft | Qt::AlignVCenter, pg.kicker);

    // The heading and the body are laid out at the reference width (the
    // painter scaled by sc), so they sit exactly where searchDemoPdf
    // measured them, whatever the zoom.
    const auto drawScaled = [&](const QRectF &r, int flags, const QString &text) {
        p.save();
        p.translate(r.topLeft());
        p.scale(sc, sc);
        p.drawText(QRectF(0, 0, r.width() / sc, r.height() / sc), flags, text);
        p.restore();
    };

    QFont titleFont(QStringLiteral("Inter Variable"));
    setPixelSizeF(titleFont, 22.0);
    titleFont.setWeight(QFont::Bold);
    p.setFont(titleFont);
    p.setPen(QColor(20, 40, 61));
    drawScaled(QRectF(44 * sc, 74 * sc, w - 88 * sc, 34 * sc), Qt::AlignLeft | Qt::AlignVCenter, pg.heading);

    QFont headFont(QStringLiteral("Inter Variable"));
    setPixelSizeF(headFont, 13.5);
    headFont.setWeight(QFont::DemiBold);

    QFont bodyFont(QStringLiteral("Inter Variable"));
    setPixelSizeF(bodyFont, 12.0);

    qreal y = 0.21 * h;
    for (const QString &line : pg.lines) {
        if (line.isEmpty()) {
            y += 0.022 * h;
            continue;
        }
        const bool isSub = line.startsWith(QStringLiteral("1.")) || line.startsWith(QStringLiteral("2."));
        p.setFont(isSub ? headFont : bodyFont);
        p.setPen(isSub ? QColor(20, 40, 61) : QColor(51, 65, 85));
        drawScaled(QRectF(44 * sc, y, w - 88 * sc, 24 * sc), Qt::AlignLeft | Qt::AlignVCenter, line);
        y += 0.036 * h;
    }

    // Code block
    const qreal cy = y + 14 * sc;
    const qreal ch = (pg.codeLines.size() * 20 + 20) * sc;
    p.setPen(QPen(QColor(226, 232, 240), qMax<qreal>(1.0, sc)));
    p.setBrush(QColor(241, 245, 249));
    p.drawRoundedRect(QRectF(44 * sc, cy, w - 88 * sc, ch), 6 * sc, 6 * sc);

    monoFont.setWeight(QFont::Medium);
    setPixelSizeF(monoFont, qMax<qreal>(8, 11.0 * sc));
    p.setFont(monoFont);
    p.setPen(QColor(20, 40, 61));
    qreal cly = cy + 12 * sc;
    for (const QString &cl : pg.codeLines) {
        p.drawText(QRectF(56 * sc, cly, w - 112 * sc, 18 * sc), Qt::AlignLeft | Qt::AlignVCenter, cl);
        cly += 20 * sc;
    }

    // Footer
    monoFont.setWeight(QFont::Normal);
    setPixelSizeF(monoFont, qMax<qreal>(8, 10 * sc));
    p.setFont(monoFont);
    p.setPen(QColor(148, 163, 184));
    p.drawText(QRectF(44 * sc, h - 38 * sc, w - 88 * sc, 20 * sc),
               Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("Page %1").arg(idx + 1));

    return img;
}

} // namespace freesbee::preview
