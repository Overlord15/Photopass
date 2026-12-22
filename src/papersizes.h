#pragma once
#include <QString>
#include <QVector>

struct PaperSize {
    QString name;
    double widthMm = 0;
    double heightMm = 0;
};

namespace PaperSizes {
// Looks for "paper_sizes.txt" next to the executable first (so you can edit it
// without rebuilding), then falls back to the copy embedded in the app.
QVector<PaperSize> load();
}
