#pragma once
#include <QImage>
#include <QLabel>

// Slim "Drag & drop or Click to choose" strip. Only loads the file; preview is elsewhere.
class DropWidget : public QLabel
{
    Q_OBJECT
public:
    explicit DropWidget(QWidget *parent = nullptr);
    const QImage &image() const { return m_image; }

signals:
    void imageLoaded(const QImage &image);

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;

private:
    bool loadFile(const QString &path);
    void updateDisplay();
    QImage m_image;
    QString m_name;
};
