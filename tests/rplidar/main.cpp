#include "mainwidget.h"

#include <QApplication>
#include "lidar.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWidget window;
    Lidar lidar;
    lidar.onScanReceived([&window](auto scan) {
        QMetaObject::invokeMethod(&window, [&window, scan = std::move(scan)] {
            // qDebug() << scan.size();
            window.setPoints(scan);
        }, Qt::QueuedConnection);
    });
    window.show();
    int exit_code = app.exec();
    lidar.shutdown();
    return exit_code;
}
