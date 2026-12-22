#pragma once
#include <QImage>
#include <QPointF>
#include <QRectF>
#include <QWidget>

// Preview/edit area. Shows the loaded photo behind a dotted frame that has the
// aspect ratio of the chosen photo size. Drag = move photo, wheel/slider = zoom.
// Only what sits inside the frame is printed (see croppedImage()).
class CropWidget : public QWidget
{
    Q_OBJECT
public:
    explicit CropWidget(QWidget *parent = nullptr);

    void setImage(const QImage &img);
    void setAspect(double w, double h);          // photo W x H (any unit); no signal emitted
    QImage croppedImage() const;                 // part inside the frame, full source resolution
    int zoomPercent() const { return int(m_zoom * 100 + 0.5); }

public slots:
    void setZoomPercent(int percent);

signals:
    void changed();
    void zoomChanged(int percent);

protected:
    void paintEvent(QPaintEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;

private:
    QRectF frameRect() const;
    double coverScale(const QRectF &frame) const;   // image px -> widget px so frame is just covered
    QRectF imageRect(const QRectF &frame) const;    // where the image is drawn (widget coords)
    void clampOffset();
    void setZoom(double z);

    QImage m_image;
    QImage m_view;            // downscaled copy used for fast painting
    double m_aspect = 35.0 / 45.0;
    double m_zoom = 1.0;      // 1 = photo just covers the frame
    QPointF m_off;            // photo centre relative to frame centre, in frame widths/heights
    bool m_dragging = false;
    QPoint m_last;
};
