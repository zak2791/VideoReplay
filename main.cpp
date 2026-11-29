#include "cameracontroller.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    CameraController c;
    c.show();
    return a.exec();
}
