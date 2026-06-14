#include "app/mainwindow.h"

#include <QApplication>
#include <QSurfaceFormat>

int main(int argc, char *argv[])
{
    QSurfaceFormat format;
    format.setSamples(4);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Qt Polar Scenario Simulator"));
    app.setOrganizationName(QStringLiteral("Open Engineering Tools"));

    MainWindow window;
    window.show();
    return app.exec();
}
