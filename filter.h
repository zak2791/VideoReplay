#ifndef FILTER_H
#define FILTER_H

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

// typedef struct FilteringContext {
//     AVFilterContext *buffersink_ctx;
//     AVFilterContext *buffersrc_ctx;
//     AVFilterGraph *filter_graph;

//     AVPacket *enc_pkt;
//     AVFrame *filtered_frame;
// } FilteringContext;

enum Status{NOT_INIT, DISABLED, INIT};

class Filter
{
public:
    Filter();

    int encode_frame(AVFrame *frame);
    int init(AVCodecContext *dec_ctx, AVCodecContext *enc_ctx, AVPixelFormat fmt, bool);

    Status getStatus(){return status;}
    AVFrame* getFrame(void){return filtered_frame;}
    void free(void);
    void close(void);

private:
    AVFilterContext *buffersink_ctx;
    AVFilterContext *buffersrc_ctx;
    AVFilterGraph *filter_graph;

    AVPacket *enc_pkt;
    AVFrame *filtered_frame;

    Status status;

    char* _av_err2str(int errnum);

    int _init(AVCodecContext *dec_ctx, AVCodecContext *enc_ctx, AVPixelFormat fmt, const char *filter_spec);
};

#endif // FILTER_H
