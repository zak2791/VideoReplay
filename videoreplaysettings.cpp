#include "videoreplaysettings.h"
#include "ui_videoreplaysettings.h"
#include <QStandardItem>

QString log_param;

char buf[AV_ERROR_MAX_STRING_SIZE];
char* __av_err2str(int errnum){
    return av_make_error_string(buf, AV_ERROR_MAX_STRING_SIZE, errnum);
}

VideoReplaySettings::VideoReplaySettings(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::VideoReplaySettings)
{
    ui->setupUi(this);
    cbWebCam1 = ui->cbWebCam1;
    cbWebCam2 = ui->cbWebCam2;
    cbWebCam3 = ui->cbWebCam3;

    cbWebParam1 = ui->cbParamWebCam1;
    cbWebParam2 = ui->cbParamWebCam2;
    cbWebParam3 = ui->cbParamWebCam3;

    cbSound = ui->cbSound;
    avdevice_register_all();
    connect(cbWebCam1, &QComboBox::activated, this, [this](int index){
        cameraSelection(1, index);
    });
    connect(cbWebCam2, &QComboBox::activated, this, [this](int index){
        cameraSelection(2, index);
    });
    connect(cbWebCam3, &QComboBox::activated, this, [this](int index){
        cameraSelection(3, index);
    });



    connect(cbWebParam1, &QComboBox::activated, this, [this](int index){
        settings->beginGroup("webcam");
        settings->setValue("param1", index);
        settings->endGroup();
        QStringList list = ui->cbParamWebCam1->currentText().split(" ");
        if(list.length() == 2){
            sRes1 = list.at(0);
            sFps1 = list.at(1).split("=").at(1);
        }
        else{
            sRes1 = "";
            sFps1 = "";
        }
    });
    connect(cbWebParam2, &QComboBox::activated, this, [this](int index){
        settings->beginGroup("webcam");
        settings->setValue("param2", index);
        settings->endGroup();
        QStringList list = ui->cbParamWebCam2->currentText().split(" ");
        if(list.length() == 2){
            sRes2 = list.at(0);
            sFps2 = list.at(1).split("=").at(1);
        }
        else{
            sRes2 = "";
            sFps2 = "";
        }
    });
    connect(cbWebParam3, &QComboBox::activated, this, [this](int index){
        settings->beginGroup("webcam");
        settings->setValue("param3", index);
        settings->endGroup();
        QStringList list = ui->cbParamWebCam3->currentText().split(" ");
        if(list.length() == 2){
            sRes3 = list.at(0);
            sFps3 = list.at(1).split("=").at(1);
        }
        else{
            sRes3 = "";
            sFps3 = "";
        }
    });

    connect(cbSound, &QComboBox::activated, this, [this](int index){
        qDebug()<<cbSound->currentText()<<cbSound->currentData(Qt::UserRole);
    });

    settings = new QSettings("settings.ini", QSettings::IniFormat, this);

    settings->beginGroup("stream");
    sUrl1 = settings->value("stream_url", "").toString();
    ui->leUrl->setText(sUrl1);
    sUrl2 = settings->value("stream_key", "").toString();
    ui->leKey->setText(sUrl2);
    sUrl = sUrl1 + "/" + sUrl2;
    sVkCamera = settings->value("stream_camera", "").toString();
    if(sVkCamera == "1") ui->rbVK1->toggle();
    else if(sVkCamera == "2") ui->rbVK2->toggle();
    else if(sVkCamera == "3") ui->rbVK3->toggle();
    else ui->rbNoVK->toggle();
    settings->endGroup();

    connect(ui->rbVK1, &QRadioButton::clicked, this, [this](){
        sVkCamera = "1";
        settings->beginGroup("stream");
        settings->setValue("stream_camera", "1");
        settings->endGroup();
    });
    connect(ui->rbVK2, &QRadioButton::clicked, this, [this](){
        sVkCamera = "2";
        settings->beginGroup("stream");
        settings->setValue("stream_camera", "2");
        settings->endGroup();
    });
    connect(ui->rbVK3, &QRadioButton::clicked, this, [this](){
        sVkCamera = "3";
        settings->beginGroup("stream");
        settings->setValue("stream_camera", "3");
        settings->endGroup();
    });
    connect(ui->rbNoVK, &QRadioButton::clicked, this, [this](){
        sVkCamera = "0";
        settings->beginGroup("stream");
        settings->setValue("stream_camera", "0");
        settings->endGroup();
    });

    connect(ui->leUrl, &QLineEdit::textEdited, this, [this](QString text){
        sUrl = text + "/" + ui->leKey->text();
        sUrl1 = text;
    });

    connect(ui->leKey, &QLineEdit::textEdited, this, [this](QString text){
        sUrl = ui->leUrl->text() + "/" + text;
        sUrl2 = text;
    });



    findWebCameras();
}

VideoReplaySettings::~VideoReplaySettings()
{
    delete ui;
    qDebug()<<"delete settings";
}

QList<QStringList> VideoReplaySettings::getCameras()
{
    QStringList sList1;
    QStringList sList2;
    QStringList sList3;
    QStringList sStream;

    sList1<<sWebCam1<<sRes1<<sFps1;
    sList2<<sWebCam2<<sRes2<<sFps2;
    sList3<<sWebCam3<<sRes3<<sFps3;
    sStream<<sVkCamera<<sUrl;

    QList<QStringList> list;
    QStringList sListSound;
    sListSound<<cbSound->currentData(Qt::UserRole).toString();
    qDebug()<<"sListSound = "<<sListSound<<cbSound->currentData(Qt::UserRole).toString()<<cbSound->currentText();
    list<<sList1<<sList2<<sList3<<sListSound<<sStream;
    return list;
}

void VideoReplaySettings::showEvent(QShowEvent *)
{

    qDebug()<<"sVkCamera = "<<sVkCamera;
    findWebCameras();
}

void VideoReplaySettings::findWebCameras()
{
    findDevices();

    QString web1;
    QString web2;
    QString web3;

    settings->beginGroup("webcam");
    web1 = settings->value("webcam1" "").toString();
    web2 = settings->value("webcam2" "").toString();
    web3 = settings->value("webcam3" "").toString();
    settings->endGroup();

    int index = ui->cbWebCam1->findData(web1, Qt::UserRole);
    if(index != -1){
        ui->cbWebCam1->setCurrentIndex(index);
        cameraSelection(1, index);
    }
    index = ui->cbWebCam2->findData(web2, Qt::UserRole);
    if(index != -1){
        ui->cbWebCam2->setCurrentIndex(index);
        cameraSelection(2, index);
    }
    index = ui->cbWebCam3->findData(web3, Qt::UserRole);
    if(index != -1){
        ui->cbWebCam3->setCurrentIndex(index);
        cameraSelection(3, index);
    }
}

void VideoReplaySettings::hideEvent(QHideEvent *)
{
    qDebug()<<"hide";
    settings->beginGroup("stream");
    settings->setValue("stream_url", sUrl1);
    settings->setValue("stream_key", sUrl2);
    settings->endGroup();
}

void VideoReplaySettings::cameraSelection(int obj, int index)
{
    settings->beginGroup("webcam");
    if(obj == 1){
        sWebCam1 = cbWebCam1->currentData(Qt::UserRole).toString();
        settings->setValue("webcam1", sWebCam1);
        listCamerasViaQDebug(sWebCam1);
        ui->cbParamWebCam1->clear();
        foreach(auto each, parseDshowOptionsLine(log_param))
            ui->cbParamWebCam1->addItem(each.getResolution() + + " fps=" + QString::number(each.getFps()));
        ui->cbParamWebCam1->setCurrentIndex(settings->value("param1", 1).toInt());
        QStringList list = ui->cbParamWebCam1->currentText().split(" ");
        if(list.length() == 2){
            sRes1 = list.at(0);
            sFps1 = list.at(1).split("=").at(1);
        }
        else{
            sRes1 = "";
            sFps1 = "";
        }
        for(int i = 1; i < cbWebCam1->count(); i++){
            if(i == index){
                SetComboBoxItemEnabled(cbWebCam2, i, false);
                SetComboBoxItemEnabled(cbWebCam3, i, false);
            }
            else{
                if(cbWebCam2->currentIndex() == i)
                    SetComboBoxItemEnabled(cbWebCam3, i, false);
                else if(cbWebCam3->currentIndex() == i)
                    SetComboBoxItemEnabled(cbWebCam2, i, false);
                else{
                    SetComboBoxItemEnabled(cbWebCam2, i, true);
                    SetComboBoxItemEnabled(cbWebCam3, i, true);
                }
            }
        }
    }
    else if(obj == 2){
        sWebCam2 = cbWebCam2->currentData(Qt::UserRole).toString();
        settings->setValue("webcam2", sWebCam2);
        listCamerasViaQDebug(sWebCam2);
        ui->cbParamWebCam2->clear();
        foreach(auto each, parseDshowOptionsLine(log_param))
            ui->cbParamWebCam2->addItem(each.getResolution() + + " fps=" + QString::number(each.getFps()));
        ui->cbParamWebCam2->setCurrentIndex(settings->value("param2", 1).toInt());
        QStringList list = ui->cbParamWebCam2->currentText().split(" ");
        if(list.length() == 2){
            sRes2 = list.at(0);
            sFps2 = list.at(1).split("=").at(1);
        }
        else{
            sRes2 = "";
            sFps2 = "";
        }
        for(int i = 1; i < cbWebCam1->count(); i++){
            if(i == index){
                SetComboBoxItemEnabled(cbWebCam1, i, false);
                SetComboBoxItemEnabled(cbWebCam3, i, false);
            }
            else{
                if(cbWebCam1->currentIndex() == i)
                    SetComboBoxItemEnabled(cbWebCam3, i, false);
                else if(cbWebCam3->currentIndex() == i)
                    SetComboBoxItemEnabled(cbWebCam1, i, false);
                else{
                    SetComboBoxItemEnabled(cbWebCam1, i, true);
                    SetComboBoxItemEnabled(cbWebCam3, i, true);
                }
            }
        }
    }
    else {
        sWebCam3 = cbWebCam3->currentData(Qt::UserRole).toString();
        settings->setValue("webcam3", sWebCam3);
        listCamerasViaQDebug(sWebCam3);
        ui->cbParamWebCam3->clear();
        foreach(auto each, parseDshowOptionsLine(log_param))
            ui->cbParamWebCam3->addItem(each.getResolution() + + " fps=" + QString::number(each.getFps()));
        ui->cbParamWebCam3->setCurrentIndex(settings->value("param3", 1).toInt());
        QStringList list = ui->cbParamWebCam3->currentText().split(" ");
        if(list.length() == 2){
            sRes3 = list.at(0);
            sFps3 = list.at(1).split("=").at(1);
        }
        else{
            sRes3 = "";
            sFps3 = "";
        }
        for(int i = 1; i < cbWebCam1->count(); i++){
            if(i == index){
                SetComboBoxItemEnabled(cbWebCam1, i, false);
                SetComboBoxItemEnabled(cbWebCam2, i, false);
            }
            else{
                if(cbWebCam1->currentIndex() == i)
                    SetComboBoxItemEnabled(cbWebCam2, i, false);
                else if(cbWebCam2->currentIndex() == i)
                    SetComboBoxItemEnabled(cbWebCam1, i, false);
                else{
                    SetComboBoxItemEnabled(cbWebCam1, i, true);
                    SetComboBoxItemEnabled(cbWebCam2, i, true);
                }
            }
        }
    }
    log_param.clear();
    settings->endGroup();
}

void VideoReplaySettings::findDevices()
{
    const AVInputFormat* fmt = av_find_input_format("dshow");
    cbWebCam1->clear();
    cbWebCam2->clear();
    cbWebCam3->clear();
    cbWebCam1->addItem("");
    cbWebCam2->addItem("");
    cbWebCam3->addItem("");

    cbWebParam1->clear();
    cbWebParam2->clear();
    cbWebParam3->clear();

    cbSound->clear();

    AVDeviceInfoList* list = nullptr;
    //int index = 0;
    int n = avdevice_list_input_sources(fmt, nullptr, nullptr, &list);
    if (n < 0) {
        qDebug()<<"Ошибка: "<< __av_err2str(n);
    } else {
        for (int i = 0; i < list->nb_devices; ++i){
            QString description = list->devices[i]->device_description;
            QString name = list->devices[i]->device_name;
            if(!name.contains("wave")){
                //index ++;
                cbWebCam1->addItem(description);
                cbWebCam1->setItemData(cbWebCam1->count() - 1, name, Qt::UserRole);

                cbWebCam2->addItem(description);
                cbWebCam2->setItemData(cbWebCam2->count() - 1, name, Qt::UserRole);

                cbWebCam3->addItem(description);
                cbWebCam3->setItemData(cbWebCam3->count() - 1, name, Qt::UserRole);
            }
            else{
                cbSound->addItem(description);
                cbSound->setItemData(cbSound->count() - 1, name, Qt::UserRole);
            }
        }
        avdevice_free_list_devices(&list);
    }
}

void VideoReplaySettings::SetComboBoxItemEnabled(QComboBox * comboBox, int index, bool enabled)
{
    auto * model = qobject_cast<QStandardItemModel*>(comboBox->model());
    assert(model);
    if(!model) return;

    auto * item = model->item(index);
    assert(item);
    if(!item) return;
    item->setEnabled(enabled);
}

QList<WebParameters> VideoReplaySettings::parseDshowOptionsLine(QString &line) {
    QList<WebParameters> param;
    qDebug()<<line;
    static QRegularExpression re(R"(mjpeg.+max\s+s=(\d+x\d+)\s+fps=(\d+))");
    QRegularExpressionMatchIterator iterator = re.globalMatch(line);
    if(!re.isValid())
        qWarning() << re.errorString();
    while(iterator.hasNext()){
        QRegularExpressionMatch match = iterator.next();
        param.append(WebParameters(match.captured(1), match.captured(2).toInt()));
    }
    return filterMaxFpsUnique(param);
}

void VideoReplaySettings::ffmpegLogToQtDebug(void*, int level, const char* fmt, va_list vl) {
    if (level > AV_LOG_INFO)
        return;
    char line[2048];
    int len = vsnprintf(line, sizeof(line) - 1, fmt, vl);
    if (len <= 0)
        return;
    log_param += line;
}

void VideoReplaySettings::listCamerasViaQDebug(QString _deviceName)
{
    avdevice_register_all();
    const AVInputFormat* fmt = av_find_input_format("dshow");
    if (!fmt) {
        qCritical() << "dshow input not found";
        return;
    }

    av_log_set_callback(ffmpegLogToQtDebug);

    AVDictionary* opts = nullptr;
    av_dict_set(&opts, "list_options", "true", 0);
    av_dict_set(&opts, "list_devices", "false", 0);

    QString deviceName = _deviceName;
    const QString url = QStringLiteral("video=%1").arg(deviceName);

    AVFormatContext* ctx = nullptr;
    int ret = avformat_open_input(&ctx, url.toUtf8().constData(), fmt, &opts);

    if (ret >= 0)
        avformat_close_input(&ctx);

    av_dict_free(&opts);
    av_log_set_callback(nullptr);
}

QList<WebParameters> VideoReplaySettings::filterMaxFpsUnique(const QList<WebParameters>& input) {
    if (input.isEmpty())
        return {};

    auto maxIt = std::max_element(input.begin(), input.end(),
                                  [](const WebParameters& a, const WebParameters& b) {
                                      return a.getFps() < b.getFps();
                                  });
    int maxFps = maxIt->getFps();

    QSet<QString> seen;
    QList<WebParameters> result;

    for (const auto& p : input) {
        if (p.getFps() != maxFps)
            continue;

        QString key = p.getResolution() + "@" + QString::number(p.getFps());
        if (!seen.contains(key)) {
            seen.insert(key);
            result.append(p);
        }
    }

    return result;
}
