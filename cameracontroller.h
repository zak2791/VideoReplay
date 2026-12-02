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



    RecordWorker rWorker;

    bool isRecording = false;

    void resizeEvent(QResizeEvent *event) override;

private slots:
    void startCameras(bool);

signals:
    void sigPacket(AVPacket*);

};

#endif // CAMERACONTROLLER_H
