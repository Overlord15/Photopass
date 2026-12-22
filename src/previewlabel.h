#pragma once
#include <QLabel>

// Label that tells us when it was resized so the preview can be redrawn at the new size.
class PreviewLabel : public QLabel
{
    Q_OBJECT
public:
    explicit PreviewLabel(QWidget *parent = nullptr) : QLabel(parent)
    {
        setAlignment(Qt::AlignCenter);
        setMinimumSize(400, 300);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        setObjectName("previewArea");
    }
signals:
    void resized();
protected:
    void resizeEvent(QResizeEvent *e) override { QLabel::resizeEvent(e); emit resized(); }
};
