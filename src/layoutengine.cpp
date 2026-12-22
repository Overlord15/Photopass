#include "layoutengine.h"
#include <algorithm>
#include <QColorSpace>
#include <cmath>

namespace Layout {

int mmToPx(double mm, int dpi)
{
    return static_cast<int>(std::lround((mm / 25.4) * dpi));
}

static PageLayout computeFor(bool landscape, const QSizeF &paperMm,
                             double photoWmm, double photoHmm, int dpi,
                             int gapPx, int marginPx)
{
    PageLayout l;
    l.dpi = dpi;
    l.landscape = landscape;
    l.pageMm = landscape ? QSizeF(std::max(paperMm.width(), paperMm.height()),
                                  std::min(paperMm.width(), paperMm.height()))
                         : QSizeF(std::min(paperMm.width(), paperMm.height()),
                                  std::max(paperMm.width(), paperMm.height()));
    l.pageW = mmToPx(l.pageMm.width(), dpi);
    l.pageH = mmToPx(l.pageMm.height(), dpi);
    // ---- 1. DPI-independent grid: everything in millimetres ----
    auto refMm = [](double refPx) { return refPx * 25.4 / kRefDpi; };
    const double borderMm = refMm(kWhiteStrokePx + kBlackStrokePx);
    const double cellWmm = photoWmm + 2 * borderMm;
    const double cellHmm = photoHmm + 2 * borderMm;
    const double gapMm = refMm(std::max(0, gapPx));
    const double marginMm = refMm(std::max(0, marginPx));
    const double availWmm = l.pageMm.width() - 2 * marginMm;
    const double availHmm = l.pageMm.height() - 2 * marginMm;
    const double eps = 1e-6;
    l.cols = availWmm + eps >= cellWmm ? 1 + int(std::floor((availWmm - cellWmm) / (cellWmm + gapMm) + eps)) : 0;
    l.rows = availHmm + eps >= cellHmm ? 1 + int(std::floor((availHmm - cellHmm) / (cellHmm + gapMm) + eps)) : 0;
    if (l.cols == 0 || l.rows == 0) l.cols = l.rows = 0;

    // ---- 2. only now apply the DPI to get pixel sizes ----
    l.photoW = std::max(1, mmToPx(photoWmm, dpi));
    l.photoH = std::max(1, mmToPx(photoHmm, dpi));
    l.whitePx = std::max(1, int(std::lround(double(kWhiteStrokePx) * dpi / kRefDpi)));
    l.blackPx = std::max(1, int(std::lround(double(kBlackStrokePx) * dpi / kRefDpi)));
    const int border = l.whitePx + l.blackPx;
    l.cellW = l.photoW + 2 * border;
    l.cellH = l.photoH + 2 * border;
    l.gap = gapPx > 0 ? std::max(1, mmToPx(gapMm, dpi)) : 0;
    l.margin = mmToPx(marginMm, dpi);

    const int gridW = l.cols * l.cellW + std::max(0, l.cols - 1) * l.gap;
    const int gridH = l.rows * l.cellH + std::max(0, l.rows - 1) * l.gap;
    l.originX = std::max(0, (l.pageW - gridW) / 2);
    l.originY = std::max(0, (l.pageH - gridH) / 2);
    return l;
}

PageLayout compute(const QSizeF &paperMm, double photoWmm, double photoHmm, int dpi, bool landscape,
                   int gapPx, int marginPx)
{
    return computeFor(landscape, paperMm, photoWmm, photoHmm, dpi, gapPx, marginPx);
}

QImage preparePhoto(const QImage &src, const QSize &target, ColorMode mode)
{
    const QSize t(std::max(1, target.width()), std::max(1, target.height()));
    QImage out;
    if (src.isNull()) {
        out = QImage(t, QImage::Format_RGB32);
        out.fill(QColor(200, 205, 210));   // placeholder before an image is loaded
    } else {
        QImage in = src;
        // Colour accuracy: convert any embedded profile (Display P3, Adobe RGB...) to sRGB so the
        // colours look the same, and flatten transparency onto white instead of dropping alpha.
        if (in.colorSpace().isValid() && in.colorSpace() != QColorSpace(QColorSpace::SRgb)
            && in.format() != QImage::Format_Grayscale8 && in.format() != QImage::Format_Grayscale16)
            in = in.convertedToColorSpace(QColorSpace(QColorSpace::SRgb));
        if (in.hasAlphaChannel()) {
            QImage flat(in.size(), QImage::Format_RGB32);
            flat.fill(Qt::white);
            QPainter fp(&flat);
            fp.drawImage(0, 0, in);
            fp.end();
            in = flat;
        }
        QImage scaled = in.scaled(t, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        const QRect crop((scaled.width() - t.width()) / 2,
                         (scaled.height() - t.height()) / 2, t.width(), t.height());
        out = scaled.copy(crop).convertToFormat(QImage::Format_RGB32);
    }
    if (mode == ColorMode::Grayscale) {
        out = out.convertToFormat(QImage::Format_Grayscale8);
    } else if (mode == ColorMode::BlackWhite) {
        out = out.convertToFormat(QImage::Format_Grayscale8)
                  .convertToFormat(QImage::Format_Mono, Qt::ThresholdDither)
                  .convertToFormat(QImage::Format_Grayscale8);
    }
    return out;
}

void render(QPainter &p, const PageLayout &l, const QImage &photo, double s)
{
    p.fillRect(QRectF(0, 0, l.pageW * s, l.pageH * s), Qt::white);
    const double black = std::max(l.blackPx * s, 1.0);
    const double white = l.whitePx * s;

    for (int r = 0; r < l.rows; ++r) {
        for (int c = 0; c < l.cols; ++c) {
            const double x = (l.originX + c * (l.cellW + l.gap)) * s;
            const double y = (l.originY + r * (l.cellH + l.gap)) * s;
            const QRectF outer(x, y, l.cellW * s, l.cellH * s);
            p.fillRect(outer, Qt::black);                                   // 2px black (outermost)
            const QRectF inner = outer.adjusted(black, black, -black, -black);
            p.fillRect(inner, Qt::white);                                   // 10px white
            const QRectF img(inner.left() + white, inner.top() + white,
                             l.photoW * s, l.photoH * s);                   // exact photo size
            p.drawImage(img, photo);
        }
    }
}

} // namespace Layout
