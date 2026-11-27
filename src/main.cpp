#include <QApplication>
#include <QImageReader>

#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QImageReader::setAllocationLimit(4096);

    QApplication app(argc, argv);

    MainWindow window;

    return app.exec();
}