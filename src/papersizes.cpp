#include "papersizes.h"
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>

namespace {
QVector<PaperSize> parse(QIODevice &dev)
{
    QVector<PaperSize> out;
    QTextStream in(&dev);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        const QStringList parts = line.split('|');
        if (parts.size() != 2) continue;
        const QStringList dims = parts[1].split('x', Qt::SkipEmptyParts);
        if (dims.size() != 2) continue;
        bool okW = false, okH = false;
        const double w = dims[0].trimmed().toDouble(&okW);
        const double h = dims[1].trimmed().toDouble(&okH);
        if (!okW || !okH || w <= 0 || h <= 0) continue;   // skips the header line
        out.push_back({parts[0].trimmed(), w, h});
    }
    return out;
}
}

QVector<PaperSize> PaperSizes::load()
{
    QFile ext(QCoreApplication::applicationDirPath() + "/paper_sizes.txt");
    if (ext.open(QIODevice::ReadOnly | QIODevice::Text)) {
        auto v = parse(ext);
        if (!v.isEmpty()) return v;
    }
    QFile res(":/paper_sizes.txt");
    if (res.open(QIODevice::ReadOnly | QIODevice::Text))
        return parse(res);
    return {};
}
