#include "mainwindow.h"
#include "dropwidget.h"
#include "previewlabel.h"
#include "cropwidget.h"

#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QColorSpace>
#include <QPainter>
#include <QPdfWriter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Photopass");
    resize(1200, 760);

    m_papers = PaperSizes::load();

    m_drop = new DropWidget;
    m_crop = new CropWidget;
    m_zoom = new QSlider(Qt::Horizontal);
    m_zoom->setRange(100, 800);
    m_zoom->setValue(100);
    m_preview = new PreviewLabel;

    m_dpi = new QComboBox;
    for (int d : {150, 300, 600, 1500}) m_dpi->addItem(QString::number(d), d);
    m_dpi->setCurrentIndex(1);   // 300

    m_paper = new QComboBox;
    int a4 = 0;
    for (int i = 0; i < m_papers.size(); ++i) {
        const auto &p = m_papers[i];
        QString nm = p.name;
        nm.replace(" x ", QString::fromUtf8(" \u00d7 "));
        m_paper->addItem(QString::fromUtf8("%1 (%2 \u00d7 %3 mm)").arg(nm)
                         .arg(p.widthMm).arg(p.heightMm), i);
        if (p.name == "A4") a4 = i;
    }
    m_paper->setCurrentIndex(a4);

    auto makeSpin = [](double v) {
        auto *s = new QDoubleSpinBox;
        s->setRange(5, 500);
        s->setDecimals(1);
        s->setSingleStep(0.5);
        s->setSuffix(" mm");
        s->setValue(v);
        return s;
    };
    m_photoW = makeSpin(35.0);   // common passport size 35 x 45
    m_photoH = makeSpin(45.0);

    m_gap = new QSpinBox;
    m_gap->setRange(0, 500);
    m_gap->setSuffix(" px");
    m_gap->setValue(Layout::kDefaultGapPx);        // between neighbouring photos
    m_margin = new QSpinBox;
    m_margin->setRange(0, 500);
    m_margin->setSuffix(" px");
    m_margin->setValue(Layout::kDefaultMarginPx);  // photos to paper edge

    // Give the number text real left padding (stylesheet padding does not reach the inner editor)
    for (QAbstractSpinBox *sb : {static_cast<QAbstractSpinBox *>(m_photoW), static_cast<QAbstractSpinBox *>(m_photoH),
                                 static_cast<QAbstractSpinBox *>(m_gap), static_cast<QAbstractSpinBox *>(m_margin)}) {
        if (auto *le = sb->findChild<QLineEdit *>())
            le->setTextMargins(8, 0, 0, 0);
    }

    m_color = new QComboBox;
    m_color->addItem(tr("Colour"), int(ColorMode::Colour));
    m_color->addItem(tr("Grayscale"), int(ColorMode::Grayscale));
    m_color->addItem(tr("Black && White"), int(ColorMode::BlackWhite));

    m_orient = new QComboBox;
    m_orient->addItem(tr("Portrait"), false);
    m_orient->addItem(tr("Landscape"), true);

    // Rotate button: only visible when rotating the paper would fit more photos
    m_rotate = new QPushButton(tr("Rotation Recommended"));
    m_rotate->setObjectName("rotateBtn");
    m_rotate->hide();
    connect(m_rotate, &QPushButton::clicked, this, &MainWindow::rotateToSuggested);

    m_info = new QLabel;
    m_info->setObjectName("info");
    m_info->setTextFormat(Qt::RichText);
    m_saveImg = new QPushButton(tr("Save Image..."));
    m_saveImg->setObjectName("saveImg");
    m_savePdf = new QPushButton(tr("Save PDF..."));
    m_savePdf->setObjectName("savePdf");

    // ---- top: preview (left) + right card (drop strip, framing area, zoom) ----
    auto *top = new QHBoxLayout;
    top->setSpacing(10);
    top->addWidget(m_preview, 3);

    auto *card = new QFrame;
    card->setObjectName("rightCard");
    auto *right = new QVBoxLayout(card);
    right->setContentsMargins(0, 0, 0, 6);
    right->setSpacing(0);
    right->addWidget(m_drop, 0);                 // slim strip: only this loads a photo
    right->addWidget(m_crop, 1);                 // preview + framing area
    auto *zoomRow = new QHBoxLayout;
    zoomRow->setContentsMargins(6, 0, 6, 0);
    auto *zoomLbl = new QLabel(tr("Zoom"));
    zoomLbl->setObjectName("small");
    zoomRow->addWidget(zoomLbl);
    zoomRow->addWidget(m_zoom, 1);
    right->addLayout(zoomRow);
    top->addWidget(card, 1);

    // ---- settings panel: four groups ----
    auto field = [](const QString &label, QWidget *w) {
        auto *col = new QVBoxLayout;
        col->setSpacing(4);
        auto *l = new QLabel(label);
        l->setObjectName("small");
        col->addWidget(l);
        col->addWidget(w);
        return col;
    };
    auto group = [](const QString &title, QLayout *f1, QLayout *f2, const QString &note = QString()) {
        auto *g = new QVBoxLayout;
        g->setSpacing(8);
        auto *head = new QHBoxLayout;
        auto *t = new QLabel(title);
        t->setObjectName("groupTitle");
        head->addWidget(t);
        head->addStretch(1);
        if (!note.isEmpty()) {
            auto *n = new QLabel(note);
            n->setObjectName("small");
            head->addWidget(n);
        }
        g->addLayout(head);
        g->addLayout(f1);
        g->addLayout(f2);
        return g;
    };
    auto vline = [] {
        auto *f = new QFrame;
        f->setObjectName("vline");
        f->setFixedWidth(1);
        return f;
    };

    auto *panel = new QFrame;
    panel->setObjectName("panel");
    auto *pl = new QHBoxLayout(panel);
    pl->setContentsMargins(14, 12, 14, 12);
    pl->setSpacing(14);
    pl->addLayout(group(tr("Paper"), field(tr("Paper size"), m_paper),
                        field(tr("Paper orientation"), m_orient)), 3);
    pl->addWidget(vline());
    pl->addLayout(group(tr("Photo size"), field(tr("Width"), m_photoW),
                        field(tr("Height"), m_photoH)), 2);
    pl->addWidget(vline());
    pl->addLayout(group(tr("Spacing"), field(tr("Gap between photos"), m_gap),
                        field(tr("Margin to paper edge"), m_margin), tr("At 300 DPI")), 2);
    pl->addWidget(vline());
    pl->addLayout(group(tr("Output"), field(tr("DPI"), m_dpi),
                        field(tr("Colour type"), m_color)), 2);

    auto *bottom = new QHBoxLayout;
    bottom->setContentsMargins(14, 6, 14, 0);
    bottom->addWidget(m_info, 1);
    bottom->addWidget(m_rotate);
    bottom->addWidget(m_saveImg);
    bottom->addWidget(m_savePdf);

    auto *root = new QVBoxLayout;
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(10);
    root->addLayout(top, 1);
    root->addWidget(panel);
    root->addLayout(bottom);
    auto *central = new QWidget;
    central->setLayout(root);
    setCentralWidget(central);

    setStyleSheet(R"(
        QMainWindow, QWidget { background:#141922; color:#e3e8ef; font-size:13px; }
        #previewArea { background:#161b24; border:1px solid #2a323e; }
        #rightCard { background:#1a202b; border:2px solid #1f8ceb; border-radius:3px; }
        #dropArea { background:#1a202b; border:none; border-bottom:1px dashed #cfd6e0; font-size:13px; }
        #dropArea:hover { background:#202735; }
        #panel { background:#1a202b; border:1px solid #2a323e; border-radius:6px; }
        #panel QLabel, #rightCard QLabel { background:transparent; }
        #groupTitle { font-weight:bold; font-size:13px; }
        #small { color:#9aa4b2; font-size:11px; }
        #vline { background:#2a323e; }
        #info { color:#9aa4b2; font-size:11px; background:transparent; }
        QComboBox, QAbstractSpinBox { background:#262e3b; border:1px solid #3a4453; border-radius:6px;
            padding:6px 8px; min-height:20px; }
        QAbstractSpinBox QLineEdit { background:transparent; border:none; }
        QComboBox QAbstractItemView { background:#262e3b; selection-background-color:#3a4453; }
        QPushButton { border:1px solid transparent; padding:9px 18px; border-radius:6px; font-size:12px; }
        #saveImg { background:#202735; border:1px solid #3a4453; color:#e3e8ef; }
        #savePdf { background:#a8c7fa; color:#10233f; }
        #rotateBtn { background:#6b1c1c; color:#ffffff; }
        QPushButton:disabled { background:#232a35; color:#6b7482; border:1px solid #2a323e; }
        QSlider::groove:horizontal { height:3px; background:#3a4453; }
        QSlider::handle:horizontal { background:#a8c7fa; width:12px; margin:-5px 0; border-radius:6px; }
    )");

    connect(m_drop, &DropWidget::imageLoaded, m_crop, &CropWidget::setImage);
    connect(m_crop, &CropWidget::changed, this, &MainWindow::refresh);
    connect(m_zoom, &QSlider::valueChanged, m_crop, &CropWidget::setZoomPercent);
    connect(m_crop, &CropWidget::zoomChanged, this, [this](int v) {
        QSignalBlocker b(m_zoom);
        m_zoom->setValue(v);
    });
    connect(m_preview, &PreviewLabel::resized, this, &MainWindow::refresh);
    connect(m_dpi, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refresh);
    connect(m_paper, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refresh);
    connect(m_color, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refresh);
    connect(m_orient, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refresh);
    connect(m_photoW, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::refresh);
    connect(m_photoH, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::refresh);
    connect(m_gap, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::refresh);
    connect(m_margin, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::refresh);
    connect(m_saveImg, &QPushButton::clicked, this, &MainWindow::saveImage);
    connect(m_savePdf, &QPushButton::clicked, this, &MainWindow::savePdf);

    refresh();
}

PageLayout MainWindow::currentLayout(bool landscape) const
{
    const int idx = m_paper->currentData().toInt();
    if (idx < 0 || idx >= m_papers.size()) return {};
    const auto &p = m_papers[idx];
    return Layout::compute(QSizeF(p.widthMm, p.heightMm), m_photoW->value(),
                           m_photoH->value(), m_dpi->currentData().toInt(), landscape,
                           m_gap->value(), m_margin->value());
}

void MainWindow::rotateToSuggested()
{
    m_orient->setCurrentIndex(m_orient->currentIndex() == 0 ? 1 : 0);
}

ColorMode MainWindow::currentColorMode() const
{
    return static_cast<ColorMode>(m_color->currentData().toInt());
}

void MainWindow::refresh()
{
    if (m_papers.isEmpty()) {
        m_info->setText(tr("paper_sizes.txt could not be loaded."));
        return;
    }
    m_crop->setAspect(m_photoW->value(), m_photoH->value());
    const bool landscape = m_orient->currentData().toBool();
    m_layout = currentLayout(landscape);
    const PageLayout &l = m_layout;

    // ---- rotate button: only when the other orientation fits more photos ----
    {
        const PageLayout alt = currentLayout(!landscape);
        m_rotate->setVisible(alt.count() > l.count());
    }

    // ---- info line: numbers that will be printed ----
    if (l.count() == 0) {
        m_info->setText(tr("Photo (%1 \u00d7 %2 mm) does not fit on this paper.")
                        .arg(m_photoW->value()).arg(m_photoH->value()));
    } else {
        QString text = tr("%1 photos on page (%2 \u00d7 %3, %4) | page %5 \u00d7 %6 px | photo %7 \u00d7 %8 px | with borders %9 \u00d7 %10 px")
                        .arg(l.count()).arg(l.cols).arg(l.rows)
                        .arg(l.landscape ? tr("landscape") : tr("portrait"))
                        .arg(l.pageW).arg(l.pageH).arg(l.photoW).arg(l.photoH)
                        .arg(l.cellW).arg(l.cellH);
        // Layout is fixed by physical size; DPI only decides if the source has enough pixels.
        const QImage crop = m_crop->croppedImage();
        if (!crop.isNull() && m_photoW->value() > 0) {
            const double eff = crop.width() / m_photoW->value() * 25.4;
            if (eff + 0.5 < l.dpi)
                text += tr("<br><span style='color:#ffb454'>Photo has only %1 DPI at this size (needs %2).</span>")
                        .arg(int(eff)).arg(l.dpi);
        }
        m_info->setText(text);
    }
    const bool canSave = !m_drop->image().isNull() && l.count() > 0;
    m_saveImg->setEnabled(canSave);
    m_savePdf->setEnabled(canSave);

    // ---- preview ----
    if (l.pageW <= 0 || l.pageH <= 0) return;
    const QSize avail = m_preview->contentsRect().size() - QSize(8, 8);
    if (avail.width() < 10 || avail.height() < 10) return;
    const double s = std::min(double(avail.width()) / l.pageW, double(avail.height()) / l.pageH);

    const QSize imgSize(std::max(1, int(std::lround(l.pageW * s))),
                        std::max(1, int(std::lround(l.pageH * s))));
    QImage canvas(imgSize, QImage::Format_ARGB32_Premultiplied);
    const QImage photo = Layout::preparePhoto(
        m_crop->croppedImage(),
        QSize(int(std::lround(l.photoW * s)), int(std::lround(l.photoH * s))),
        currentColorMode());
    QPainter p(&canvas);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    Layout::render(p, l, photo, s);
    p.setPen(QColor(120, 120, 120));
    p.drawRect(canvas.rect().adjusted(0, 0, -1, -1));
    p.end();
    m_preview->setPixmap(QPixmap::fromImage(canvas));
}

QImage MainWindow::renderFullPage(bool *ok)
{
    *ok = false;
    const PageLayout l = m_layout;
    const bool gray = currentColorMode() != ColorMode::Colour;
    QImage page(l.pageW, l.pageH, gray ? QImage::Format_Grayscale8 : QImage::Format_RGB32);
    if (page.isNull()) {
        QMessageBox::critical(this, "Photopass",
            tr("Not enough memory for a %1 x %2 px page.\nTry a lower DPI or a smaller paper.")
                .arg(l.pageW).arg(l.pageH));
        return {};
    }
    const QImage photo = Layout::preparePhoto(m_crop->croppedImage(), QSize(l.photoW, l.photoH),
                                              currentColorMode());
    QPainter p(&page);
    Layout::render(p, l, photo, 1.0);
    p.end();
    const int dpm = int(std::lround(l.dpi / 0.0254));
    if (!gray) page.setColorSpace(QColorSpace::SRgb);   // pixels were converted to sRGB on load
    page.setDotsPerMeterX(dpm);
    page.setDotsPerMeterY(dpm);
    *ok = true;
    return page;
}

void MainWindow::saveImage()
{
    QString path = QFileDialog::getSaveFileName(
        this, tr("Save print sheet"), "photopass_sheet.png", tr("PNG (*.png)"));
    if (path.isEmpty()) return;
    if (QFileInfo(path).suffix().toLower() != "png") path += ".png";

    QApplication::setOverrideCursor(Qt::WaitCursor);
    bool ok = false;
    const QImage page = renderFullPage(&ok);
    const bool saved = ok && page.save(path, "PNG");   // PNG is lossless: pixels are written as rendered
    QApplication::restoreOverrideCursor();
    if (ok && !saved) QMessageBox::warning(this, "Photopass", tr("Failed to save the file."));
}

void MainWindow::savePdf()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Save print sheet as PDF"), "photopass_sheet.pdf", tr("PDF (*.pdf)"));
    if (path.isEmpty()) return;

    QApplication::setOverrideCursor(Qt::WaitCursor);
    bool ok = false;
    const QImage page = renderFullPage(&ok);
    if (ok) {
        const PageLayout l = m_layout;
        QPdfWriter pdf(path);
        pdf.setResolution(l.dpi);
        pdf.setPageSize(QPageSize(l.pageMm, QPageSize::Millimeter));
        pdf.setPageMargins(QMarginsF(0, 0, 0, 0));
        QPainter p(&pdf);
        p.drawImage(0, 0, page);   // 1 device px == 1 image px at this resolution
        p.end();
    }
    QApplication::restoreOverrideCursor();
}
