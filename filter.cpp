#include "filter.h"
#include "qdebug.h"
#include "qlogging.h"

Filter::Filter() {
    status = NOT_INIT;
}

int Filter::_init(AVCodecContext *dec_ctx, AVCodecContext *enc_ctx, AVPixelFormat fmt, const char *filter_spec)
{
    char args[512];
    int ret = 0;
    const AVFilter *buffersrc = NULL;
    const AVFilter *buffersink = NULL;
    buffersrc_ctx = NULL;
    buffersink_ctx = NULL;
    AVFilterInOut *outputs = avfilter_inout_alloc();
    AVFilterInOut *inputs  = avfilter_inout_alloc();
    filter_graph = avfilter_graph_alloc();
    status = NOT_INIT;

    if (!outputs || !inputs || !filter_graph) {
        ret = AVERROR(ENOMEM);
        goto end;
    }
    if (dec_ctx->codec_type == AVMEDIA_TYPE_VIDEO) {
        buffersrc = avfilter_get_by_name("buffer");
        buffersink = avfilter_get_by_name("buffersink");
        if (!buffersrc || !buffersink) {
            av_log(NULL, AV_LOG_ERROR, "filtering source or sink element not found\n");
            ret = AVERROR_UNKNOWN;
            goto end;
        }

        snprintf(args, sizeof(args),
                 "video_size=%dx%d:pix_fmt=%d:time_base=%d/%d:pixel_aspect=%d/%d",
                 dec_ctx->width, dec_ctx->height, fmt,//dec_ctx->pix_fmt,
                 dec_ctx->pkt_timebase.num, dec_ctx->pkt_timebase.den,
                 dec_ctx->sample_aspect_ratio.num,
                 dec_ctx->sample_aspect_ratio.den);

        qDebug()<<"args = "<<args;

        qDebug()<<"dec_ctx->pix_fmt = "<<dec_ctx->pix_fmt;
        qDebug()<<"enc_ctx->pix_fmt = "<<enc_ctx->pix_fmt;

        ret = avfilter_graph_create_filter(&buffersrc_ctx, buffersrc, "in",
                                           args, NULL, filter_graph);
        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot create buffer source\n");
            qDebug()<<"Cannot create buffer source";
            goto end;
        }

        buffersink_ctx = avfilter_graph_alloc_filter(filter_graph, buffersink, "out");
        if (!buffersink_ctx) {
            av_log(NULL, AV_LOG_ERROR, "Cannot create buffer sink\n");
            qDebug()<<"Cannot create buffer sink";
            ret = AVERROR(ENOMEM);
            goto end;
        }

        ret = av_opt_set_array(buffersink_ctx, "pixel_formats", AV_OPT_SEARCH_CHILDREN,
                               0, 1, AV_OPT_TYPE_PIXEL_FMT, &enc_ctx->pix_fmt);


        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot set output pixel format: %s\n", _av_err2str(ret));
            qDebug()<<_av_err2str(ret);
            goto end;
        }

        ret = avfilter_init_dict(buffersink_ctx, NULL);
        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot initialize buffer sink\n");
            goto end;
        }
    } else if (dec_ctx->codec_type == AVMEDIA_TYPE_AUDIO) {
        char buf[64];
        buffersrc = avfilter_get_by_name("abuffer");
        buffersink = avfilter_get_by_name("abuffersink");
        if (!buffersrc || !buffersink) {
            av_log(NULL, AV_LOG_ERROR, "filtering source or sink element not found\n");
            ret = AVERROR_UNKNOWN;
            goto end;
        }

        if (dec_ctx->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC)
            av_channel_layout_default(&dec_ctx->ch_layout, dec_ctx->ch_layout.nb_channels);
        av_channel_layout_describe(&dec_ctx->ch_layout, buf, sizeof(buf));
        snprintf(args, sizeof(args),
                 "time_base=%d/%d:sample_rate=%d:sample_fmt=%s:channel_layout=%s",
                 dec_ctx->pkt_timebase.num, dec_ctx->pkt_timebase.den, dec_ctx->sample_rate,
                 av_get_sample_fmt_name(dec_ctx->sample_fmt),
                 buf);
        ret = avfilter_graph_create_filter(&buffersrc_ctx, buffersrc, "in",
                                           args, NULL, filter_graph);
        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot create audio buffer source\n");
            goto end;
        }

        buffersink_ctx = avfilter_graph_alloc_filter(filter_graph, buffersink, "out");
        if (!buffersink_ctx) {
            av_log(NULL, AV_LOG_ERROR, "Cannot create audio buffer sink\n");
            ret = AVERROR(ENOMEM);
            goto end;
        }

        ret = av_opt_set_bin(buffersink_ctx, "sample_fmts",
                             (uint8_t*)&enc_ctx->sample_fmt, sizeof(enc_ctx->sample_fmt),
                             AV_OPT_SEARCH_CHILDREN);
        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot set output sample format\n");
            goto end;
        }

        av_channel_layout_describe(&enc_ctx->ch_layout, buf, sizeof(buf));
        ret = av_opt_set(buffersink_ctx, "ch_layouts",
                         buf, AV_OPT_SEARCH_CHILDREN);
        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot set output channel layout\n");
            goto end;
        }

        ret = av_opt_set_bin(buffersink_ctx, "sample_rates",
                             (uint8_t*)&enc_ctx->sample_rate, sizeof(enc_ctx->sample_rate),
                             AV_OPT_SEARCH_CHILDREN);
        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot set output sample rate\n");
            goto end;
        }

        if (enc_ctx->frame_size > 0)
            av_buffersink_set_frame_size(buffersink_ctx, enc_ctx->frame_size);

        ret = avfilter_init_dict(buffersink_ctx, NULL);
        if (ret < 0) {
            av_log(NULL, AV_LOG_ERROR, "Cannot initialize audio buffer sink\n");
            goto end;
        }
    } else {
        ret = AVERROR_UNKNOWN;
        goto end;
    }

    /* Endpoints for the filter graph. */
    outputs->name       = av_strdup("in");
    outputs->filter_ctx = buffersrc_ctx;
    outputs->pad_idx    = 0;
    outputs->next       = NULL;

    inputs->name       = av_strdup("out");
    inputs->filter_ctx = buffersink_ctx;
    inputs->pad_idx    = 0;
    inputs->next       = NULL;

    if (!outputs->name || !inputs->name) {
        ret = AVERROR(ENOMEM);
        goto end;
    }

    if ((ret = avfilter_graph_parse_ptr(filter_graph, filter_spec,
                                        &inputs, &outputs, NULL)) < 0)
        goto end;

    if ((ret = avfilter_graph_config(filter_graph, NULL)) < 0)
        goto end;

    /* Fill FilteringContext */
    //fctx->buffersrc_ctx = buffersrc_ctx;
    //fctx->buffersink_ctx = buffersink_ctx;
    //fctx->filter_graph = filter_graph;

end:
    avfilter_inout_free(&inputs);
    avfilter_inout_free(&outputs);

    return ret;
}

int Filter::init(AVCodecContext *dec_ctx, AVCodecContext *enc_ctx, AVPixelFormat fmt, bool isStream)
{
    const char *filter_spec;
    QString filter;
    if(isStream){
            filter = "drawbox=%1:ih-%2-3*%1:(iw-%1*10)*0.45+%1*3:%2+2*%1:blue@0.5:t=fill, "
                     "drawbox=%1*2 :ih-%2-2*%1: (iw-%1*10)*0.35: %2:black:t=fill, "
                     "drawtext=fontsize=%2/2.5:fontcolor=White:fontfile=calibrib.ttf:textfile=name_blue.txt:x=%1*2+(%2-th)/2: y=h-%2-2*%1+(%2-th)/2: reload=1: line_spacing=5, "
                     "drawbox=%1*3+(iw-%1*10)*0.35: ih-%2-2*%1: (iw-%1*10)/10: %2:black:t=fill, "
                     "drawbox=%1*2+(iw-%1*4)*4.5/10: ih-%2-2*%1: (iw-%1*4)/10: %2:black:t=fill, "
                     "drawtext=fontsize=%2*4/5:fontcolor=White:fontfile=calibrib.ttf:textfile=rate_blue.txt:x=%1*3+(w-%1*10)*0.35+((w-%1*10)/10-tw)/2: y=h-%2-2*%1+(%2-th)/2: reload=1: shadowcolor=blue:shadowx=4: shadowy=4, "
                     "drawtext=fontsize=%2*4/5:fontcolor=LightGreen:fontfile=calibrib.ttf:textfile=time.txt:x=%1*2+(w-%1*4)*4.5/10+((w-%1*4)/10-tw)/2 :y=h-%2-2*%1+(%2-th)/2 :reload=1, "
                     "drawbox=iw-(iw-%1*10)*0.45-%1*3-%1: ih-%2-3*%1: (iw-%1*10)*0.45+%1*3: %2+2*%1:red@0.5:t=fill, "
                     "drawbox=iw-(iw-%1*10)*0.45-%1*3: ih-%2-2*%1: (iw-%1*10)/10: %2: black:t=fill, "
                     "drawtext=fontsize=%2*4/5:fontcolor=white:fontfile=calibrib.ttf:textfile=rate_red.txt: x=w-(w-%1*10)*0.45-%1*3+((w-%1*10)/10-tw)/2 :y=h-%2-2*%1+(%2-th)/2 :reload=1: shadowcolor=red: shadowx=4: shadowy=4, "
                     "drawbox=iw-w-%1*2 :ih-%2-2*%1: (iw-%1*10)*0.35: %2:black:t=fill, "
                     "drawtext=fontsize=%2/2.5:fontcolor=white:fontfile=calibrib.ttf:textfile=name_red.txt: x=w-(w-%1*10)*0.35-%1*2+(%2-th)/2: y=h-%2-2*%1+(%2-th)/2: reload=1: line_spacing=5";
    }
    else{
        filter = "drawtext=text='?':fontfile=arial.ttf:fontsize=100:x=w/2:y=h/2:fontcolor=red@0.2";
    }
    //QString filter = "drawbox=x=0:y=0:w=384:h=216:color=red";//"drawtext=text='Hello World':fontfile=arial.ttf:fontsize=100:x=w/2:y=h/2:fontcolor=red@0.2";
    QString f;
    if(isStream)
        f = filter.arg(20).arg(100);
    else
        f = filter;

    std::string str = f.toStdString();
    filter_spec = str.c_str();
    qDebug()<<filter_spec;

    //const char *filter_spec_ = "format=nv12,drawbox=x=0:y=0:w=384:h=216:color=red";

    //filter_ctx = (FilteringContext*)av_malloc(sizeof(*filter_ctx));
    buffersrc_ctx  = NULL;
    buffersink_ctx = NULL;
    filter_graph   = NULL;
    int ret = _init(dec_ctx, enc_ctx, fmt, filter_spec);
    if (ret){
        status = DISABLED;
        return status;
    }

    enc_pkt = av_packet_alloc();
    if (!enc_pkt){
        status = DISABLED;
        return status;
    }

    filtered_frame = av_frame_alloc();
    if (!filtered_frame){
        //enabledFilter = false;
        //av_free(filter_ctx);
        status = DISABLED;
        return status;
    }
    //enabledFilter = true;
    status = INIT;
    return status;
}

void Filter::free()
{
    if(filter_graph != NULL)
        avfilter_graph_free(&filter_graph);
}

char *Filter::_av_err2str(int errnum)
{
    char buf[AV_ERROR_MAX_STRING_SIZE];
    return av_make_error_string(buf, AV_ERROR_MAX_STRING_SIZE, errnum);
}

int Filter::encode_frame(AVFrame *frame)
{
    //qDebug()<<"fw0 = "<<frame->width;
    //FilteringContext *filter = filter_ctx;
    int ret = 0;
    /* push the decoded frame into the filtergraph */
    ret = av_buffersrc_add_frame_flags(buffersrc_ctx,
                                       frame, AV_BUFFERSRC_FLAG_KEEP_REF);
    if (ret < 0) {
        qDebug()<<"Error while feeding the filtergraph";
        return ret;
    }

    /* pull filtered frames from the filtergraph */
    while (1) {
        ret = av_buffersink_get_frame(buffersink_ctx,
                                      filtered_frame);
        if (ret < 0) {
            /* if no more frames for output - returns AVERROR(EAGAIN)
             * if flushed and no more frames for output - returns AVERROR_EOF
             * rewrite retcode to 0 to show it as normal procedure completion
             */
            if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
                ret = 0;
            else
                qDebug()<<QString::fromUtf8(_av_err2str(ret))<<ret;
            break;
        }
        filtered_frame->time_base = av_buffersink_get_time_base(buffersink_ctx);
        filtered_frame->pict_type = AV_PICTURE_TYPE_NONE;
    }
    //qDebug()<<"fw1 = "<<frame->width;
    return ret;
}


