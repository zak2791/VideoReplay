#ifndef RECORDWORKER_H
#define RECORDWORKER_H

#include "qobject.h"
#include <QMap>

extern "C" {
#include <libavutil/avassert.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libavutil/mathematics.h>
#include <libavutil/timestamp.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavutil/imgutils.h>
#include <libavutil/hwcontext.h>
#include <libavfilter/buffersink.h>
#include <libavfilter/buffersrc.h>
#include <libavutil/common.h>
#include <libavutil/frame.h>
#include <libavutil/samplefmt.h>
}

class RecordWorker : public QObject
{
    Q_OBJECT
public:
    RecordWorker(QObject *parent = nullptr);

    ~RecordWorker();

    QString url;

public slots:
    void start(QString, QList<AVCodecContext*>);
    void stop(void);
    //void setAvailableCams();
    void packetHandler(AVPacket*);

private:
    QList<AVStream*> vStreams;
    //AVStream* v2Stream;
    //AVStream* v3Stream;
    AVStream* aStream;
    AVFormatContext* outputContext;
    // AVCodecContext* v1_context;
    // AVCodecContext* v2_context;
    // AVCodecContext* v3_context;
    // AVCodecContext* a_context;

    int start_a_pts;
    int start_v1_pts;
    int start_v2_pts;
    int start_v3_pts;

    int addNewVideoStream(AVFormatContext *context, int);//QList<int>, int);
    int addNewAudioStream(AVFormatContext *context);
    qlonglong startPtsVideo1 = -1;

    bool isRecord = false;

signals:
    void started(void);
    void stopped(void);

};

#endif // RECORDWORKER_H
