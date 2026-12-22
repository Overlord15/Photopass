#pragma once
#include <QMainWindow>
#include <QVector>
#include "layoutengine.h"
#include "papersizes.h"

class QComboBox;
class QWidget;
class QDoubleSpinBox;
class QSpinBox;
class QLabel;
class QPushButton;
class DropWidget;
class PreviewLabel;
class CropWidget;
class QSlider;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void refresh();
    void saveImage();
    void savePdf();
    void rotateToSuggested();

private:
    QImage renderFullPage(bool *ok);
    PageLayout currentLayout(bool landscape) const;
    ColorMode currentColorMode() const;

    DropWidget *m_drop;
    CropWidget *m_crop;
    QSlider *m_zoom;
    PreviewLabel *m_preview;
    QComboBox *m_dpi;
    QComboBox *m_paper;
    QComboBox *m_color;
    QComboBox *m_orient;
    QPushButton *m_rotate;
    QDoubleSpinBox *m_photoW;
    QDoubleSpinBox *m_photoH;
    QSpinBox *m_gap;
    QSpinBox *m_margin;
    QLabel *m_info;
    QPushButton *m_saveImg;
    QPushButton *m_savePdf;

    QVector<PaperSize> m_papers;
    PageLayout m_layout;
};
