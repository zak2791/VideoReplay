#ifndef VIDEOREPLAYSETTINGS_H
#define VIDEOREPLAYSETTINGS_H

#include "qcombobox.h"
#include <QDialog>
#include <QSettings>

#include "webparameters.h"

extern "C" {
    #include <libavdevice/avdevice.h>
    #include <libavformat/avformat.h>
}

namespace Ui {
class VideoReplaySettings;
}

class VideoReplaySettings : public QDialog
{
    Q_OBJECT

public:
    explicit VideoReplaySettings(QWidget *parent = nullptr);
    ~VideoReplaySettings();
    QList<QStringList> getCameras(void);

private:
    Ui::VideoReplaySettings *ui;
    void showEvent(QShowEvent*) override;
    void findWebCameras(void);

    QComboBox* cbWebCam1;
    QComboBox* cbWebCam2;
    QComboBox* cbWebCam3;
    QComboBox* cbWebParam1;
    QComboBox* cbWebParam2;
    QComboBox* cbWebParam3;
    QComboBox* cbSound;
    QString sWebCam1 = "";  //name
    QString sWebCam2 = "";
    QString sWebCam3 = "";
    QString sRes1 = "";     //resolution
    QString sRes2 = "";
    QString sRes3 = "";
    QString sFps1 = "";     //fps
    QString sFps2 = "";
    QString sFps3 = "";
    QString sUrl;
    QString sUrl1;
    QString sUrl2;
    QString sVkCamera;

    void hideEvent(QHideEvent*) override;
    void findDevices(void);

    void SetComboBoxItemEnabled(QComboBox *comboBox, int index, bool enabled);

    QList<WebParameters> parseDshowOptionsLine(QString &line);
    QList<WebParameters> filterMaxFpsUnique(const QList<WebParameters> &input);
    static void ffmpegLogToQtDebug(void *, int level, const char *fmt, va_list vl);
    void listCamerasViaQDebug(QString _deviceName);

    QSettings* settings;

private slots:
    void cameraSelection(int, int);

signals:
    void sigWebCameras(QList<QStringList>);

};

#endif // VIDEOREPLAYSETTINGS_H
