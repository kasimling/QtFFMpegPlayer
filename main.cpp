#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationDisplayName("Qt6 FFmpeg Video Player");
    app.setApplicationName("QtFFmpegPlayer");

    MainWindow window;
    window.show();

    return app.exec();
}
