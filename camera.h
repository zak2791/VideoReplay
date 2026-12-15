#ifndef CAMERA_H
#define CAMERA_H

#include "cameraworker.h"
#include "qpushbutton.h"
#include <QOpenGLWidget>

extern "C" {
#include <libavcodec/avcodec.h>
}

class Camera : public QOpenGLWidget
{
    Q_OBJECT

public:
    Camera(QWidget *parent = nullptr);
    ~Camera();
    void setUrl(QString s){urlStream = s;}
    void setNumberVTrack(int num){vtrack_number = num;}

public slots:
    void drawFrame(QImage);
    void startStop(QStringList);
    void setAEncoder(AVCodecContext* ctx){a_context = ctx;}
    void setVEncoder(AVCodecContext* ctx){v_context = ctx;}

    AVCodecContext* getVEncoder(void){return v_context;}
    AVCodecContext* getAEncoder(void){return a_context;}

private:
    QImage image;
    CameraWorker* worker;
    QThread* workerThread;
    QPushButton* btn;
    QString urlStream;
    AVCodecContext* v_context;
    AVCodecContext* a_context;
    int vtrack_number;

private slots:


protected:
    void paintEvent(QPaintEvent *event) override;

signals:
    void sigPacket(AVPacket*);

};

#endif // CAMERA_H
