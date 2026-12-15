#include "camera.h"
//#include "ui_camera.h"
#include <QPainter>
#include <QThread>

Camera::Camera(QWidget *parent):QOpenGLWidget(parent)
{

    workerThread = new QThread(this);
    worker = NULL;

    v_context = NULL;
    a_context = NULL;

    btn = new QPushButton("start", this);

    connect(workerThread, &QThread::finished, this, [this](){
        qDebug()<<"finished"<<workerThread;
        QImage img(width(), height(), QImage::Format_RGB32);
        img.fill(Qt::red);
        drawFrame(img);
        btn->setText("start");
    });

    connect(workerThread, &QThread::started, this, [this](){
        qDebug()<<"started"<<workerThread;
        btn->setText("stop");

    });

    // worker = new CameraWorker("");
    // connect(worker, &CameraWorker::sigImage, this, &Camera::drawFrame);
    // worker->moveToThread(workerThread);
    // connect(workerThread, &QThread::started, worker, &CameraWorker::start);
    // connect(btn, &QPushButton::clicked, this, &Camera::startStop);
    // connect(worker, &CameraWorker::sigStop, workerThread, &QThread::quit);

}

Camera::~Camera()
{
    //delete ui;
    qDebug()<<"Camera::~Camera()"<<objectName();
    if(workerThread->isRunning()){
        worker->stop();
        workerThread->quit();
        workerThread->wait();
    }
    if(worker != NULL){
        worker->deleteLater();
        worker = NULL;
    }
}

void Camera::drawFrame(QImage img)
{
    image = img;
    update();
}

void Camera::startStop(QStringList cam)
{
    qDebug()<<"startStop = "<<objectName()<<cam<<urlStream;
    if(!workerThread->isRunning()){
        if(cam.length() == 4 && cam.at(0) != ""){
            worker = new CameraWorker(cam, urlStream, vtrack_number);
            connect(worker, &CameraWorker::sigImage, this, &Camera::drawFrame);
            worker->moveToThread(workerThread);
            connect(workerThread, &QThread::started, worker, &CameraWorker::start);
            connect(worker, &CameraWorker::sigPacket, this, &Camera::sigPacket);
            connect(worker, &CameraWorker::sigStop, workerThread, &QThread::quit);
            connect(worker, &CameraWorker::sigVEncoder, this, &Camera::setVEncoder);
            connect(worker, &CameraWorker::sigAEncoder, this, &Camera::setAEncoder);
            workerThread->start();
        }
    }
    else{
        worker->stop();
        worker->deleteLater();
        worker = NULL;
        v_context = NULL;
        a_context = NULL;
    }
}

void Camera::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter;
    painter.begin(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.drawImage(QRect(0, 0, width(), height()), image);
    painter.end();
}



