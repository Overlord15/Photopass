#include <QApplication>
#include <QIcon>
#include <QImageReader>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Photopass");
    app.setDesktopFileName("Photopass");   // must match Photopass.desktop (Wayland icon)

#ifdef HAS_APP_ICON
    app.setWindowIcon(QIcon(QStringLiteral(":/Photopass.svg")));
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // Qt 6 limits images to 256 MB by default; 1500 DPI sheets are far larger.
    QImageReader::setAllocationLimit(0);
#endif

    MainWindow w;
    w.show();
    return app.exec();
}
