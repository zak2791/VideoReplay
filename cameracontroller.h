#ifndef CAMERACONTROLLER_H
#define CAMERACONTROLLER_H

#include <QWidget>
#include "camera.h"
#include "recordworker.h"
#include "videoreplaysettings.h"

namespace Ui {
class CameraController;
}

class CameraController : public QWidget
{
    Q_OBJECT

public:
    explicit CameraController(QWidget *parent = nullptr);
    ~CameraController();

private:
    Ui::CameraController *ui;
    VideoReplaySettings settings;

    QStringList webCams;
    Camera* camera1;
    Camera* camera2;
    Camera* camera3;

    // AVCodecContext* ctx_audio;
    // AVCodecContext* ctx_video1;
    // AVCodecContext* ctx_video2;
    // AVCodecContext* ctx_video3;

    QStringList listCam1;
    QStringList listCam2;
    QStringList listCam3;

    RecordWorker rWorker;

    bool isRecording = false;

    QList<AVCodecContext*> getEncoders(void);

    void resizeEvent(QResizeEvent *event) override;

private slots:
    void startCameras(bool);

signals:
    void sigPacket(AVPacket*);

};

#endif // CAMERACONTROLLER_H
