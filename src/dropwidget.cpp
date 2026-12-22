#include "dropwidget.h"
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QMessageBox>
#include <QMimeData>
#include <QPixmap>
#include <QUrl>

DropWidget::DropWidget(QWidget *parent) : QLabel(parent)
{
    setAcceptDrops(true);
    setAlignment(Qt::AlignCenter);
    setCursor(Qt::PointingHandCursor);
    setFixedHeight(90);
    setWordWrap(true);
    setObjectName("dropArea");
    updateDisplay();
}

bool DropWidget::loadFile(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);   // respect EXIF rotation
    const QImage img = reader.read();
    if (img.isNull()) {
        QMessageBox::warning(this, tr("Photopass"),
                             tr("Could not open image:\n%1").arg(reader.errorString()));
        return false;
    }
    m_image = img;
    m_name = QFileInfo(path).fileName();
    updateDisplay();
    emit imageLoaded(m_image);
    return true;
}

void DropWidget::updateDisplay()
{
    if (m_image.isNull())
        setText(tr("Drag & drop\nor\nClick to choose"));
    else
        setText(tr("%1\nDrag & drop or click to change").arg(m_name));
}

void DropWidget::resizeEvent(QResizeEvent *e)
{
    QLabel::resizeEvent(e);
}

void DropWidget::dragEnterEvent(QDragEnterEvent *e)
{
    if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void DropWidget::dropEvent(QDropEvent *e)
{
    const auto urls = e->mimeData()->urls();
    if (!urls.isEmpty() && urls.first().isLocalFile())
        loadFile(urls.first().toLocalFile());
}

void DropWidget::mouseReleaseEvent(QMouseEvent *e)
{
    QLabel::mouseReleaseEvent(e);
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Choose a photo"), QString(),
        tr("Images (*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.webp);;All files (*)"));
    if (!path.isEmpty()) loadFile(path);
}
