#pragma once
#include <QImage>
#include <QPainter>
#include <QSize>
#include <QSizeF>

enum class ColorMode { Colour, Grayscale, BlackWhite };

struct PageLayout {
    int dpi = 0;
    bool landscape = false;
    QSizeF pageMm;          // oriented page size in mm
    int pageW = 0, pageH = 0;   // page size in pixels
    int photoW = 0, photoH = 0; // photo (image only) size in pixels
    int cellW = 0, cellH = 0;   // photo + white + black stroke
    int whitePx = 0, blackPx = 0; // border strokes in pixels at this DPI
    int gap = 0;                // space between cells (for cutting)
    int margin = 0;             // unprintable / safe margin around page
    int cols = 0, rows = 0;
    int originX = 0, originY = 0; // top-left of the centred grid
    int count() const { return cols * rows; }
};

namespace Layout {
// Strokes are added OUTSIDE the photo size, so the photo itself stays exact.
// Border strokes, gap and margin are defined in pixels AT THIS REFERENCE DPI and are
// converted to millimetres, so the number of photos on a page never depends on the DPI.
constexpr int kRefDpi = 300;
constexpr int kWhiteStrokePx = 10;
constexpr int kBlackStrokePx = 2;
constexpr int kDefaultGapPx    = 5;   // default gap between neighbouring photos (pixels)
constexpr int kDefaultMarginPx = 5;   // default distance from photos to the paper edge (pixels)

// Pixels = (mm / 25.4) * DPI
int mmToPx(double mm, int dpi);

// Lays out photos (always upright) on the paper in the requested paper orientation.
PageLayout compute(const QSizeF &paperMm, double photoWmm, double photoHmm, int dpi, bool landscape,
                   int gapPx = kDefaultGapPx, int marginPx = kDefaultMarginPx);

// Scales (cover + centre-crop) the source to the exact target size and applies colour mode.
QImage preparePhoto(const QImage &src, const QSize &target, ColorMode mode);

// Draws the page. `scale` = 1.0 for full-resolution output, <1 for previews.
// `photo` must already be sized round(photoW*scale) x round(photoH*scale).
void render(QPainter &p, const PageLayout &l, const QImage &photo, double scale);
}
