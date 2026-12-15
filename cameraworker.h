#ifndef CAMERAWORKER_H
#define CAMERAWORKER_H

#include "filter.h"
#include "qobject.h"
#include <QImage>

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
#include <libavutil/mem.h>
#include <libavformat/avformat.h>
#include <libavdevice/avdevice.h>
#include <libavutil/audio_fifo.h>
#include <libavutil/time.h>

#include <stdbool.h>
}

class CameraWorker  : public QObject
{
    Q_OBJECT
public:
    CameraWorker(QStringList, QString, int);

public slots:
    void start(void);
    void stop(void);

private:
    QImage avFrame2QImage(AVFrame *frame);
    bool isWorking = false;
    bool openCamera(void);
    const AVInputFormat* ifmt;
    int MAX_COUNT;
    QString device;
    AVFormatContext* in = NULL;
    QString fps;
    QString v_size;
    QString url_stream = "";
    //FilteringContext *filter_ctx;
    AVHWDeviceType hwType;
    //bool enabledFilter = false;
    AVCodecContext* venc = NULL;
    AVCodecContext* venc_stream = NULL;
    AVCodecContext* vdec = NULL;
    Filter filter;
    Filter filter_stream;
    AVPacket* copy_packet;

    SwrContext* swr = NULL;
    SwsContext* sws = NULL;

    bool isRegistered;

    int camera_number;


    int send_frame(AVCodecContext*,
                   AVFrame* f,
                   AVFormatContext*,
                   AVFormatContext*,
                   int/*AVStream**/, AVStream*);

    bool createEncoder(QString);

    //int filter_encode_write_frame(AVFrame *frame);
    //int init_filter(FilteringContext *fctx, AVCodecContext *dec_ctx, AVCodecContext *enc_ctx, AVPixelFormat fmt, const char *filter_spec);
    //int initFilter(AVCodecContext *dec_ctx, AVCodecContext *enc_ctx, AVPixelFormat fmt);
signals:
    void sigImage(QImage);
    void sigStop(void);
    void sigPacket(AVPacket*);
    void sigVEncoder(AVCodecContext*);
    void sigAEncoder(AVCodecContext*);

};

#endif // CAMERAWORKER_H
