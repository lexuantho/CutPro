#include "ui/MainWindow.h"
#include <QApplication>
#include <QStyleFactory>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("CutPro");
    QApplication::setApplicationVersion("1.2");
    QApplication::setOrganizationName("CutPro");

    // Giao diện hiện đại hơn một chút
    app.setStyle(QStyleFactory::create("Fusion"));

    cutpro::MainWindow w;
    w.show();
    return app.exec();
}
