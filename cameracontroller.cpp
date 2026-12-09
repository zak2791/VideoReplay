#include "cameracontroller.h"
#include "ui_cameracontroller.h"


CameraController::CameraController(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CameraController)
{
    ui->setupUi(this);

    camera1 = ui->Camera1;
    camera2 = ui->Camera2;
    camera3 = ui->Camera3;

    //RecordWorker* rWorker = new RecordWorker("");
    //QThread recThread = QThread(this);
    connect(camera1, &Camera::sigPacket, &rWorker, &RecordWorker::packetHandler);

    connect(ui->btnRecord, &QPushButton::clicked, this, [this](){
        if(isRecording){
            rWorker.stop();
            isRecording = false;
        }
        else{
            rWorker.start("out.mp4", {camera1->getVEncoder(), camera1->getAEncoder()});
            isRecording = true;
        }

    });

    //rWorker->moveToThread(&recThread);
    //recThread.start();

    connect(ui->btnSettings, &QPushButton::clicked, &settings, &VideoReplaySettings::show);

    connect(ui->checkBox, &QCheckBox::clicked, this, &CameraController::startCameras);
}

CameraController::~CameraController()
{
    delete ui;
}

void CameraController::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    resize(width(), static_cast<int>(width() / 2.8));
}

void CameraController::startCameras(bool b)
{
    if(b){
        QList<QStringList> list = settings.getCameras();
        qDebug()<<"startCameras = "<<list;
        QStringList l = list.at(0);
        QString sound = list.at(3).at(0);
        if(l.at(0) != ""){
            l.append(sound);
            qDebug()<<"l1 = "<<l;
            camera1->startStop(l);

        }
        l = list.at(1);
        if(l.at(0) != ""){
            //l.append(sound);
            qDebug()<<"l2 = "<<l<<camera2;
            camera2->startStop(l);

        }
        l = list.at(2);
        if(l.at(0) != ""){
            //l.append(sound);
            camera3->startStop(l);
        }
    }
    else{
        camera1->startStop({""});
        camera2->startStop({""});
        camera3->startStop({""});
    }

    // if(b)
    //     camera1->startStop(webCams);
    // else
    //     camera1->startStop({""});
}
