#include "cameracontroller.h"
#include "ui_cameracontroller.h"


CameraController::CameraController(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CameraController)
{
    ui->setupUi(this);

    camera1 = ui->Camera1;
    //camera1->setNumberVTrack(1);
    camera2 = ui->Camera2;
    //camera2->setNumberVTrack(2);
    camera3 = ui->Camera3;
    //camera3->setNumberVTrack(3);

    //RecordWorker* rWorker = new RecordWorker("");
    //QThread recThread = QThread(this);
    connect(camera1, &Camera::sigPacket, &rWorker, &RecordWorker::packetHandler);
    connect(camera2, &Camera::sigPacket, &rWorker, &RecordWorker::packetHandler);
    connect(camera3, &Camera::sigPacket, &rWorker, &RecordWorker::packetHandler);

    connect(ui->btnRecord, &QPushButton::clicked, this, [this](){
        if(isRecording){
            rWorker.stop();
            isRecording = false;
        }
        else{
            //getEncoders();
            rWorker.start("out.mp4", getEncoders());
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

QList<AVCodecContext*> CameraController::getEncoders()
{
    AVCodecContext* a_ctx;
    AVCodecContext* v1_ctx;
    AVCodecContext* v2_ctx;
    AVCodecContext* v3_ctx;
    a_ctx = NULL;
    if(listCam1.at(0) != ""){
        v1_ctx = camera1->getVEncoder();
        a_ctx = camera1->getAEncoder();
    }
    else
        v1_ctx = NULL;

    if(listCam2.at(0) != ""){
        v2_ctx = camera2->getVEncoder();
        if(a_ctx == NULL) a_ctx = camera2->getAEncoder();
    }
    else
        v2_ctx = NULL;

    if(listCam3.at(0) != ""){
        v3_ctx = camera3->getVEncoder();
        if(a_ctx == NULL) a_ctx = camera3->getAEncoder();
    }
    else
        v3_ctx = NULL;
    return {a_ctx, v1_ctx, v2_ctx, v3_ctx};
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
        listCam1 = list.at(0);
        listCam2 = list.at(1);
        listCam3 = list.at(2);
        QString sound = list.at(3).at(0);

        if(listCam1.at(0) != ""){
            listCam1.append(sound);
            camera1->setNumberVTrack(1);
            if(list.at(4).at(0) == "1") camera1->setUrl(list.at(4).at(1));
            camera1->startStop(listCam1);
        }

        if(listCam2.at(0) != ""){
            if(listCam1.at(0) == ""){
                listCam2.append(sound);
                camera2->setNumberVTrack(1);
            }
            else{
                listCam2.append("");
                camera2->setNumberVTrack(2);
            }
            if(list.at(4).at(0) == "2") camera2->setUrl(list.at(4).at(1));
            camera2->startStop(listCam2);
        }

        if(listCam3.at(0) != ""){
            if(listCam1.at(0) == "" && listCam2.at(0) == ""){
                camera3 ->setNumberVTrack(1);
                listCam3.append(sound);
            }
            else{
                if((listCam1.at(0) == "" && listCam2.at(0) != "") ||
                   (listCam1.at(0) != "" && listCam2.at(0) == ""))
                    camera3 ->setNumberVTrack(2);
                else
                    camera3 ->setNumberVTrack(3);
                listCam3.append("");
            }
            if(list.at(4).at(0) == "3") camera3->setUrl(list.at(4).at(1));
            camera3->startStop(listCam3);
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
