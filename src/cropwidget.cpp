#include "cropwidget.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

static constexpr double kMaxZoom = 8.0;

CropWidget::CropWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(220, 160);
    setObjectName("cropArea");
    setCursor(Qt::OpenHandCursor);
}

void CropWidget::setImage(const QImage &img)
{
    m_image = img;
    m_view = img.isNull() ? QImage()
                          : img.scaled(1600, 1600, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_zoom = 1.0;
    m_off = QPointF();
    emit zoomChanged(100);
    update();
    emit changed();
}

void CropWidget::setAspect(double w, double h)
{
    if (w <= 0 || h <= 0) return;
    m_aspect = w / h;
    clampOffset();
    update();
}

QRectF CropWidget::frameRect() const
{
    const QRectF area = QRectF(rect()).adjusted(14, 14, -14, -14);
    double w = area.width(), h = w / m_aspect;
    if (h > area.height()) { h = area.height(); w = h * m_aspect; }
    return QRectF(area.center().x() - w / 2, area.center().y() - h / 2, w, h);
}

double CropWidget::coverScale(const QRectF &f) const
{
    if (m_image.isNull()) return 1.0;
    return std::max(f.width() / m_image.width(), f.height() / m_image.height());
}

QRectF CropWidget::imageRect(const QRectF &f) const
{
    const double s = coverScale(f) * m_zoom;
    const double w = m_image.width() * s, h = m_image.height() * s;
    const QPointF c = f.center() + QPointF(m_off.x() * f.width(), m_off.y() * f.height());
    return QRectF(c.x() - w / 2, c.y() - h / 2, w, h);
}

void CropWidget::clampOffset()
{
    if (m_image.isNull()) { m_off = QPointF(); return; }
    const QRectF f = frameRect();
    const QRectF r = imageRect(f);
    const double mx = std::max(0.0, (r.width() - f.width()) / (2 * f.width()));
    const double my = std::max(0.0, (r.height() - f.height()) / (2 * f.height()));
    m_off.setX(std::clamp(m_off.x(), -mx, mx));
    m_off.setY(std::clamp(m_off.y(), -my, my));
}

void CropWidget::setZoom(double z)
{
    z = std::clamp(z, 1.0, kMaxZoom);
    if (m_image.isNull() || std::abs(z - m_zoom) < 1e-6) return;
    m_off *= z / m_zoom;          // zoom about the frame centre
    m_zoom = z;
    clampOffset();
    emit zoomChanged(zoomPercent());
    update();
    emit changed();
}

void CropWidget::setZoomPercent(int percent) { setZoom(percent / 100.0); }

QImage CropWidget::croppedImage() const
{
    if (m_image.isNull()) return {};
    const QRectF f = frameRect();
    const QRectF r = imageRect(f);
    const double s = r.width() / m_image.width();     // image px -> widget px
    QRectF src((f.left() - r.left()) / s, (f.top() - r.top()) / s, f.width() / s, f.height() / s);
    QRect ir(int(std::floor(src.left())), int(std::floor(src.top())),
             std::max(1, int(std::lround(src.width()))), std::max(1, int(std::lround(src.height()))));
    ir = ir.intersected(m_image.rect());
    if (ir.isEmpty()) return m_image;
    return m_image.copy(ir);
}

void CropWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.fillRect(rect(), QColor(0x1b, 0x1b, 0x1b));
    const QRectF f = frameRect();

    if (m_image.isNull()) {
        p.setPen(QColor(150, 150, 150));
        p.drawText(f.adjusted(14, 14, -14, -14), Qt::AlignCenter | Qt::TextWordWrap,
                   tr("Preview\nLoad a photo above, then move / zoom it inside the frame"));
    } else {
        const QRectF r = imageRect(f);
        p.setOpacity(0.35);                         // outside the frame: dimmed, not printed
        p.drawImage(r, m_view);
        p.setOpacity(1.0);
        p.save();
        p.setClipRect(f);                           // inside the frame: this is what prints
        p.drawImage(r, m_view);
        p.restore();
    }

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(0, 0, 0), 4));
    p.drawRect(f);
    QPen dot(QColor(255, 255, 255), 2, Qt::DotLine);
    p.setPen(dot);
    p.drawRect(f);
}

void CropWidget::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton || m_image.isNull()) return;
    m_dragging = true;
    m_last = e->pos();
    setCursor(Qt::ClosedHandCursor);
}

void CropWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (!m_dragging) return;
    const QRectF f = frameRect();
    const QPoint d = e->pos() - m_last;
    m_last = e->pos();
    m_off += QPointF(d.x() / f.width(), d.y() / f.height());
    clampOffset();
    update();
    emit changed();
}

void CropWidget::mouseReleaseEvent(QMouseEvent *)
{
    m_dragging = false;
    setCursor(Qt::OpenHandCursor);
}

void CropWidget::mouseDoubleClickEvent(QMouseEvent *)
{
    // reset
    if (m_image.isNull()) return;
    m_off = QPointF();
    m_zoom = 1.0;
    emit zoomChanged(100);
    update();
    emit changed();
}

void CropWidget::wheelEvent(QWheelEvent *e)
{
    const double steps = e->angleDelta().y() / 120.0;
    if (steps != 0) setZoom(m_zoom * std::pow(1.1, steps));
    e->accept();
}

void CropWidget::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    clampOffset();
    emit changed();
}
