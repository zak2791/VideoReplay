#include "cameracontroller.h"

#include <QApplication>
#include <QMetaType>

extern "C" {
    #include <libavcodec/avcodec.h>
}

Q_DECLARE_METATYPE(AVPacket*);

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    qRegisterMetaType<AVPacket*>("AVPacket*");
    CameraController c;
    c.show();
    return a.exec();
}
