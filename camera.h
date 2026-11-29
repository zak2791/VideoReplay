#ifndef CAMERA_H
#define CAMERA_H

#include "cameraworker.h"
#include "qpushbutton.h"
#include <QOpenGLWidget>

class Camera : public QOpenGLWidget
{
    Q_OBJECT

public:
    Camera(QWidget *parent = nullptr);
    ~Camera();
    void setUrl(QString s){urlStream = s;}

public slots:
    void drawFrame(QImage);
    void startStop(QStringList);

private:
    QImage image;
    CameraWorker* worker;
    QThread* workerThread;
    QPushButton* btn;
    QString urlStream;

private slots:


protected:
    void paintEvent(QPaintEvent *event) override;

};

#endif // CAMERA_H
