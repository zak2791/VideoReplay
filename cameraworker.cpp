#include "cameraworker.h"

#include "qdebug.h"
#include "qeventloop.h"
#include "qimage.h"
#include <QTimer>

//#define nullptr ((void*)0)

AVCodecContext *dec_ctx;
AVCodecContext *dec_audio_ctx;
//AVFrame* vfr = NULL;

void delay(int millisecondsToWait) {
    QEventLoop loop;
    QTimer::singleShot(millisecondsToWait, &loop, &QEventLoop::quit);
    loop.exec();
}

char* _av_err2str(int errnum){
    char buf[AV_ERROR_MAX_STRING_SIZE];
    return av_make_error_string(buf, AV_ERROR_MAX_STRING_SIZE, errnum);
}

static char g_err[AV_ERROR_MAX_STRING_SIZE];
static const char* e(int r) { av_strerror(r, g_err, sizeof g_err); return g_err; }
static float g_gain = 4.0f;
static int64_t c = 0;
// SwrContext* swr = NULL;
// SwsContext* sws = NULL;
int CameraWorker::send_frame(AVCodecContext* enc, AVFrame* f,
                             AVFormatContext* of,AVFormatContext* of_vk, int index/*AVStream* st*/, AVStream* st_vk) {
    int ret = avcodec_send_frame(enc, f);
    if (ret < 0 && ret != AVERROR_EOF) return ret;
    AVPacket* pkt = av_packet_alloc();

    while (avcodec_receive_packet(enc, pkt) >= 0) {
        copy_packet = av_packet_alloc();
        pkt->stream_index = index;//st->index;
        av_packet_ref(copy_packet, pkt);

        //av_packet_rescale_ts(pkt, enc->time_base, st_vk->time_base);


        //copy_packet = av_packet_clone(pkt);


        // qDebug() << "Packet size:" << pkt->size
        //          << "dts:" << pkt->dts
        //          << "pts:" << pkt->pts
        //          << "key_frame:" << pkt->flags;

        if(url_stream != ""){
            av_packet_rescale_ts(pkt, enc->time_base, st_vk->time_base);
            qDebug()<<av_interleaved_write_frame(of_vk, pkt);
        }


        //av_packet_rescale_ts(copy_packet, enc->time_base, st->time_base);

        // qDebug() << "Packet copy_packet size:" << copy_packet->size
        //          << "copy_packet dts:" << copy_packet->dts
        //          << "copy_packet pts:" << copy_packet->pts
        //          << "copy_packet key_frame:" << copy_packet->flags<<copy_packet;

        //qDebug()<<av_interleaved_write_frame(of_vk, copy_packet);

        //qDebug()<<"copy_packet->stream_index = "<<copy_packet->stream_index;
        emit sigPacket(copy_packet);

        //av_packet_unref(pkt);
        //av_packet_unref(copy_packet);
    }
    av_packet_free(&pkt);
    //if(copy_packet)
    //    av_packet_free(&copy_packet);

    return 0;
}

bool CameraWorker::createEncoder(QString sEncoder)
{
    AVHWDeviceType hw_type = AV_HWDEVICE_TYPE_NONE;

    const AVCodec* vc = avcodec_find_encoder_by_name(sEncoder.toStdString().c_str());


    if(vc){
        if(sEncoder == "h264_nvenc"){
            hw_type = AV_HWDEVICE_TYPE_CUDA;
        }
        else if(sEncoder == "h264_qsv"){
            hw_type = AV_HWDEVICE_TYPE_QSV;
        }
        else if(sEncoder == "h264_amf"){
            hw_type = AV_HWDEVICE_TYPE_AMF;
        }
        else if(sEncoder == "libx264"){
            hw_type = AV_HWDEVICE_TYPE_NONE;
        }
    }
    else if(sEncoder == "libx264"){
        vc = avcodec_find_encoder(AV_CODEC_ID_H264);
        if(!vc)
            return false;
        else{
            hw_type = AV_HWDEVICE_TYPE_NONE;
        }
    }
    else{
        return false;
    }

    venc = avcodec_alloc_context3(vc);
    venc->width   = vdec->width;
    venc->height  = vdec->height;
    venc->time_base = AVRational{1, 90000};
    venc->framerate = AVRational{fps.toInt(), 1};
    venc->bit_rate  = 6000000;           // 6 Мбит/с — хороший баланс для 1080p30
    venc->max_b_frames = 0;
    venc->gop_size = 30;
    venc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

    if(url_stream != ""){
        venc_stream = avcodec_alloc_context3(vc);
        venc_stream->width   = vdec->width;
        venc_stream->height  = vdec->height;
        venc_stream->time_base = AVRational{1, 90000};
        venc_stream->framerate = AVRational{fps.toInt(), 1};
        venc_stream->bit_rate  = 6000000;           // 6 Мбит/с — хороший баланс для 1080p30
        venc_stream->max_b_frames = 0;
        venc_stream->gop_size = 30;
        venc_stream->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    AVBufferRef* hwdev = NULL;

    if (hw_type != AV_HWDEVICE_TYPE_NONE) {
        int hr = av_hwdevice_ctx_create(&hwdev, hw_type, NULL, NULL, 0);
        if (hr < 0) {
            avcodec_free_context(&venc);
            if(url_stream != "")
                avcodec_free_context(&venc_stream);
            return false;
        }
        venc->hw_device_ctx = av_buffer_ref(hwdev);
        if(url_stream != "")
            venc_stream->hw_device_ctx = av_buffer_ref(hwdev);

        // Для аппаратных энкодеров нужен NV12 — sws сам подстроится
        venc->pix_fmt = AV_PIX_FMT_NV12;
        if(url_stream != "")
            venc_stream->pix_fmt = AV_PIX_FMT_NV12;
    } else {
        venc->pix_fmt = AV_PIX_FMT_YUV420P;
        if(url_stream != "")
            venc_stream->pix_fmt = AV_PIX_FMT_YUV420P;

    }

    if (avcodec_open2(venc, vc, NULL) < 0) {
        fprintf(stderr, "venc open failed\n");
        avcodec_free_context(&venc);
        if(url_stream != "")
            avcodec_free_context(&venc_stream);
        return false;
    }

    if(url_stream != ""){
        if (avcodec_open2(venc_stream, vc, NULL) < 0) {
            fprintf(stderr, "venc open failed\n");
            avcodec_free_context(&venc);
            avcodec_free_context(&venc_stream);
            return false;
        }
    }

    return true;
}

CameraWorker::CameraWorker(QStringList cam, QString url, int num):camera_number(num)
{
    //av_log_set_level(AV_LOG_QUIET);

    avdevice_register_all();

    avformat_network_init();

    isWorking = false;
    ifmt = av_find_input_format("dshow");

    if (!ifmt) { fprintf(stderr, "dshow недоступен в этой сборке\n"); return; }

    device = QString("video=") + cam.at(0);

    fps = cam.at(2);
    v_size = cam.at(1);

    if(cam.at(3) != "")
        device += QString(":audio=") + cam.at(3);

    qDebug()<<"device = "<<device;

    //copy_packet = av_packet_alloc();
    url_stream = url;
    qDebug()<<"url_stream = "<<url_stream;
    //url_stream = "rtmp://127.0.0.1:1935/test/stream";//"rtmp://127.0.0.1:1935/test/stream";//"rtmp://ovsu.okcdn.ru/input/17719585811228_21520991980060_laoi36emay";
    MAX_COUNT = 10;

    isRegistered = true;

}

QImage CameraWorker::avFrame2QImage(AVFrame *frame)
{
    struct SwsContext *img_convert_ctx = NULL;
    img_convert_ctx = sws_getContext(frame->width, frame->height,
                                     (AVPixelFormat)frame->format, frame->width, frame->height,
                                     AV_PIX_FMT_RGB24, SWS_FAST_BILINEAR, NULL, NULL, NULL);//SWS_BICUBIC

    if (img_convert_ctx == nullptr)
    {
        return QImage();
    }

    QImage img(frame->width, frame->height, QImage::Format_RGB888);

    int outputLinesize[3];

    av_image_fill_linesizes(outputLinesize, AV_PIX_FMT_RGB24, frame->width);

    uint8_t *outputDst[] = {img.bits()};

    sws_scale(img_convert_ctx, frame->data, frame->linesize, 0, frame->height, outputDst, outputLinesize);

    sws_freeContext(img_convert_ctx);
    return img;
}

bool CameraWorker::openCamera()
{
    delay(100);
    //if (vfr) av_frame_free(&vfr);
    AVDictionary* opts = NULL;
    av_dict_set(&opts, "video_size", v_size.toStdString().c_str(), 0);
    av_dict_set(&opts, "framerate", fps.toStdString().c_str(), 0);
    av_dict_set(&opts, "audio_buffer_size", "50", 0);
    av_dict_set( &opts, "vcodec", "mjpeg", 0 );
    //av_dict_set(&opts, "PixelFormat", av_strdup("MJPG"), 0);
    int ret = avformat_open_input(&in, device.toStdString().c_str(), ifmt, &opts);
    if (ret < 0) {
        qDebug()<<"open input: "<<e(ret);
        return false;
    }
    avformat_find_stream_info(in, NULL);
    //vfr = NULL;
    av_dict_free(&opts);
    return true;
}

void CameraWorker::stop(){
    qDebug()<<"CameraWorker::stop() "<<isWorking;
    isWorking = false;
}

void CameraWorker::start()
{
    int ret;
    isWorking = true;

    const char* outfn = "out.mp4";//"rtmp://ovsu.okcdn.ru/input/17481222728476_21137757112860_5qki4bzsra";//"out.mp4";
    //const char* outst = url_stream.toStdString().c_str();

    int64_t av_offset_ms = 500; // компенсация задержки аудио

    if(!openCamera()){
        isWorking = false;
        emit sigStop();
        return;
    }

    int vidx = av_find_best_stream(in, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    int aidx = av_find_best_stream(in, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);

    if (vidx >= 0) {
        const AVCodec* d = avcodec_find_decoder(in->streams[vidx]->codecpar->codec_id);
        vdec = avcodec_alloc_context3(d);
        avcodec_parameters_to_context(vdec, in->streams[vidx]->codecpar);
        vdec->pkt_timebase.num = in->streams[vidx]->time_base.num;
        vdec->pkt_timebase.den = in->streams[vidx]->time_base.den;

        if (avcodec_open2(vdec, d, NULL) < 0) { fprintf(stderr, "vdec\n"); return; }

    }
    qDebug()<<"codec = "<<vdec->codec_descriptor<<vdec->codec_id;
    //qDebug()<<"stream "<<vidx<<in->streams[vidx]->time_base.den<<in->streams[vidx]->time_base.num;
    //qDebug()<<"dec "<<vidx<<vdec->time_base.den<<vdec->time_base.num;

    AVCodecContext* adec = NULL;
    if (aidx >= 0) {
        const AVCodec* d = avcodec_find_decoder(in->streams[aidx]->codecpar->codec_id);
        adec = avcodec_alloc_context3(d);
        avcodec_parameters_to_context(adec, in->streams[aidx]->codecpar);
        if (avcodec_open2(adec, d, NULL) < 0) { fprintf(stderr, "adec\n"); return; }
    }

    // ---- выход: mp4 ----
    AVFormatContext* out = NULL;
    if (avformat_alloc_output_context2(&out, NULL, NULL, outfn) < 0) return;

    AVFormatContext* context_stream = NULL;
    if(url_stream != "")
        if (avformat_alloc_output_context2(&context_stream, NULL, "flv", url_stream.toStdString().c_str()) < 0){
            //return;
            url_stream = "";
        }

    /*---- видеокодер: libx264, фолбэк на MJPEG ----*/
    //AVCodecContext* venc = NULL;
    //AVCodecContext* venc_stream = NULL;
    AVStream* vst = NULL;
    AVStream* vk_stream = NULL;



    // ---- аудиокодер AAC ----
    AVCodecContext* enc = NULL;
    AVCodecContext* enc_stream = NULL;
    AVStream* ost = NULL;
    AVStream* vk_a_stream = NULL;
    if (aidx >= 0) {
        const AVCodec* ec = avcodec_find_encoder(AV_CODEC_ID_AAC);
        enc = avcodec_alloc_context3(ec);
        enc->sample_fmt  = AV_SAMPLE_FMT_FLTP;
        enc->sample_rate = adec->sample_rate > 0 ? adec->sample_rate : 44100;
        av_channel_layout_default(&enc->ch_layout, 2);
        enc->bit_rate  = 128000;
        enc->time_base = AVRational{1, enc->sample_rate};
        if (avcodec_open2(enc, ec, NULL) < 0) { fprintf(stderr, "aenc\n"); return; }

        emit sigAEncoder(enc);

        ost = avformat_new_stream(out, NULL);
        avcodec_parameters_from_context(ost->codecpar, enc);
        ost->time_base = enc->time_base;

        const AVCodec* ec_stream = avcodec_find_encoder(AV_CODEC_ID_AAC);
        enc_stream = avcodec_alloc_context3(ec_stream);
        enc_stream->sample_fmt  = AV_SAMPLE_FMT_FLTP;
        enc_stream->sample_rate = adec->sample_rate > 0 ? adec->sample_rate : 44100;
        av_channel_layout_default(&enc_stream->ch_layout, 2);
        enc_stream->bit_rate  = 128000;
        enc_stream->time_base = AVRational{1, enc_stream->sample_rate};
        if (avcodec_open2(enc_stream, ec_stream, NULL) < 0) { fprintf(stderr, "aenc\n"); return; }

        vk_a_stream = avformat_new_stream(context_stream, NULL);
        avcodec_parameters_from_context(vk_a_stream->codecpar, enc);
        vk_a_stream->time_base = enc->time_base;
    }

    if (vidx >= 0) {
        if(!createEncoder("h264_nvenc")){
            if(!createEncoder("h264_qsv")){
                if(!createEncoder("h264_amf")){
                    if(!createEncoder("libx264")){
                        qDebug()<<"err encoder";
                        return;
                    }
                }
            }
        }
        emit sigVEncoder(venc);
        //vst = avformat_new_stream(out, NULL);
        //avcodec_parameters_from_context(vst->codecpar, venc);
        //vst->time_base = venc->time_base;
        //vst->avg_frame_rate = venc->framerate;

        if(url_stream != ""){
            vk_stream = avformat_new_stream(context_stream, NULL);
            avcodec_parameters_from_context(vk_stream->codecpar, venc_stream);
            vk_stream->time_base = venc_stream->time_base;
            vk_stream->avg_frame_rate = venc_stream->framerate;
        }

    }



    // if (!(out->oformat->flags & AVFMT_NOFILE))
    //     if (avio_open(&out->pb, outfn, AVIO_FLAG_WRITE) < 0) { fprintf(stderr, "avio_open\n"); return; }
    // av_dump_format(out, -1, outfn, 1);
    // if (avformat_write_header(out, NULL) < 0) { fprintf(stderr, "header\n"); return; }

    if(url_stream != ""){
        if (!(context_stream->oformat->flags & AVFMT_NOFILE))
            if (avio_open(&context_stream->pb, url_stream.toStdString().c_str(), AVIO_FLAG_WRITE) < 0) {
                //fprintf(stderr, "avio_open context_stream \n");
                //return;
                avcodec_free_context(&venc_stream);
                avcodec_free_context(&enc_stream);
                url_stream = "";
            }
    }
    if(url_stream != ""){
        av_dump_format(context_stream, -1, url_stream.toStdString().c_str(), 1);
        if (avformat_write_header(context_stream, NULL) < 0) { fprintf(stderr, "header context_stream \n"); return; }
    }

    // ---- общее состояние ----
    AVPacket* pkt = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();

    // аудио: resampler + fifo + gain
    SwrContext* swr = NULL;
    AVAudioFifo* fifo = NULL;
    bool swr_ready = false;
    //int64_t audio_pts = 0;   // ЕДИНСТВЕННЫЙ счётчик аудио-PTS на всю программу
    //int64_t a_last_pts = INT64_MIN;   // для строгой монотонности, как у видео

    int64_t a_next_pts = AV_NOPTS_VALUE;   // единственный счётчик аудио-PTS



    bool first_audio_pts = true;
    int64_t f_a_pts = 0;
    int64_t frame_dur = av_rescale_q(1, AVRational{1, 30}, venc->time_base); // 3000 тиков при 1/90000
    qDebug()<<"frame_dur = "<<frame_dur;

    AVFrame* ofr = NULL;
    if (aidx >= 0) {
        ofr = av_frame_alloc();
        ofr->format = enc->sample_fmt;
        ofr->sample_rate = enc->sample_rate;
        av_channel_layout_copy(&ofr->ch_layout, &enc->ch_layout);
        ofr->nb_samples = enc->frame_size; // AAC: 1024
        av_frame_get_buffer(ofr, 0);
    }

    // видео: конвертер + wall-clock PTS


    int64_t t0 = 0;
    int64_t t0_a = 0;
    int count = 0;

    // HPF ~100 Гц: срезаем гул и низкочастотный фон
    const float fc = 100.0f;
    const float rc = 1.0f / (2.0f * 3.14159265f * fc);
    float dt = 0.0;
    if(aidx >= 0) dt = 1.0f / (float)enc->sample_rate;
    const float hp_a = rc / (rc + dt);
    float hp_prev_x[8] = {0}, hp_prev_y[8] = {0};

    AVFrame* vfr = NULL;

    auto push_audio = [&]() {
        int64_t t = av_gettime_relative();
        if(t0_a == 0)
            t0_a = t;
        int64_t now = av_rescale_q(t - t0_a, AVRational{1, 1000000}, enc->time_base);
        // якоримся к wall-clock при старте и когда звук отстал больше 200 мс
        if (a_next_pts == AV_NOPTS_VALUE ||
            now - a_next_pts > 200 * (enc->sample_rate / 1000))
            a_next_pts = now;

        ofr->pts = a_next_pts;
        //qDebug()<<"ofr->pts = "<<ofr->pts;
        a_next_pts += ofr->nb_samples;
        send_frame(enc, ofr, out, context_stream, 0/*ost*/, vk_a_stream);
    };

    while (isWorking) {
        ret = av_read_frame(in, pkt);
        while(ret < 0){
            while(!openCamera());
            ret = av_read_frame(in, pkt);
        }
        if (pkt->stream_index == aidx) {
            avcodec_send_packet(adec, pkt);
            av_packet_unref(pkt);
            while (avcodec_receive_frame(adec, frame) >= 0) {
                if (!swr_ready) {
                    ret = swr_alloc_set_opts2(&swr,
                                              &enc->ch_layout, enc->sample_fmt, enc->sample_rate,
                                              &frame->ch_layout, (AVSampleFormat)frame->format,
                                              frame->sample_rate, 0, nullptr);
                    if (ret < 0 || swr_init(swr) < 0) return;
                    fifo = av_audio_fifo_alloc(enc->sample_fmt,
                                               enc->ch_layout.nb_channels, 4096);
                    swr_ready = true;
                }
                int dst_nb = (int)av_rescale_rnd(
                    swr_get_delay(swr, frame->sample_rate) + frame->nb_samples,
                    enc->sample_rate, frame->sample_rate, AV_ROUND_UP);
                if (av_audio_fifo_space(fifo) < dst_nb)
                    ret = av_audio_fifo_realloc(fifo, av_audio_fifo_size(fifo) + dst_nb);

                uint8_t** conv = NULL;
                av_samples_alloc_array_and_samples(&conv, NULL,
                                                   enc->ch_layout.nb_channels, dst_nb, enc->sample_fmt, 0);
                int n = swr_convert(swr, conv, dst_nb,
                                    (const uint8_t**)frame->extended_data,
                                    frame->nb_samples);

                if (n > 0) {
                    // HPF -> gain -> клип
                    for (int ch = 0; ch < enc->ch_layout.nb_channels; ++ch) {
                        float* p = (float*)conv[ch];
                        for (int i = 0; i < n; ++i) {
                            float x = p[i];
                            float y = hp_a * (hp_prev_y[ch] + x - hp_prev_x[ch]);
                            hp_prev_x[ch] = x;
                            hp_prev_y[ch] = y;
                            float s = y * g_gain;
                            p[i] = s > 1.0f ? 1.0f : (s < -1.0f ? -1.0f : s);
                        }
                    }
                    av_audio_fifo_write(fifo, (void**)conv, n);

                    while (av_audio_fifo_size(fifo) >= ofr->nb_samples) {
                        av_audio_fifo_read(fifo, (void**)ofr->data, ofr->nb_samples);
                        push_audio();
                    }
                }
                av_freep(&conv[0]);
                av_freep(&conv);
            }
        } else if (pkt->stream_index == vidx) {
            qDebug()<<"avcodec_send_packet = "<<avcodec_send_packet(vdec, pkt);
            av_packet_unref(pkt);
            while (avcodec_receive_frame(vdec, frame) >= 0) {
                if (!vfr) {
                    vfr = av_frame_alloc();
                    vfr->format = venc->pix_fmt;
                    vfr->width  = frame->width;
                    vfr->height = frame->height;
                    av_frame_get_buffer(vfr, 0);


                    //qDebug()<<"-3vfr->width = "<<vfr->width;

                    sws = sws_getContext(frame->width, frame->height,
                                         (AVPixelFormat)frame->format,
                                         vfr->width, vfr->height, venc->pix_fmt,
                                         SWS_BILINEAR, NULL, NULL, NULL);
                    //qDebug()<<"??? "<<vdec->pkt_timebase.num<<vdec->pkt_timebase.den<<pkt->time_base.den<<pkt->time_base.num;
                    //qDebug()<<"-2vfr->width = "<<vfr->width;
                }

                //qDebug()<<"-1vfr->width = "<<vfr->width<<frame->width;

                sws_scale(sws, frame->data, frame->linesize, 0, frame->height,
                          vfr->data, vfr->linesize);

                if(!isRegistered){
                    if(filter.getStatus() == NOT_INIT){
                        filter.init(vdec, venc, (AVPixelFormat)vfr->format, false);
                        //qDebug()<<"filter????????????????????????????";
                    }
                }

                if(url_stream != ""){
                    if(filter_stream.getStatus() == NOT_INIT){
                        filter_stream.init(vdec, venc, (AVPixelFormat)vfr->format, true);
                    }
                }


                int64_t t = av_gettime_relative();
                if(t0 == 0)
                    t0 = t;
                int64_t pts = av_rescale_q(t - t0, AVRational{1, 1000000}, venc->time_base);
                pts += av_rescale_q(av_offset_ms, AVRational{1, 1000}, venc->time_base);

                vfr->pts = pts;
                //qDebug()<<"0vfr->width = "<<vfr->width;

                count++;
                if(filter.getStatus() == INIT){
                    if(filter.encode_frame(vfr) == 0){
                        if(filter_stream.getStatus() == INIT){
                            if(filter_stream.encode_frame(filter.getFrame()) == 0){
                                send_frame(venc, filter_stream.getFrame(), out, context_stream, camera_number/*vst*/, vk_stream);
                                if(count > MAX_COUNT)
                                    emit sigImage(avFrame2QImage(filter_stream.getFrame()));
                                av_frame_unref(filter_stream.getFrame());
                            }
                        }
                        else{
                            send_frame(venc, filter.getFrame(), out, context_stream, camera_number/*vst*/, vk_stream);
                            if(count > MAX_COUNT)
                                emit sigImage(avFrame2QImage(filter.getFrame()));
                        }
                        av_frame_unref(filter.getFrame());
                    }
                }
                else{
                    //qDebug()<<"1vfr->width = "<<vfr->width;
                    if(count > MAX_COUNT)
                        emit sigImage(avFrame2QImage(vfr));
                    send_frame(venc, vfr, out, context_stream, camera_number/*vst*/, vk_stream);
                    //av_frame_unref(filter_ctx->filtered_frame);
                }
                if(count > MAX_COUNT)
                    count = 0;
                //av_frame_unref(vfr);
                //emit sigImage(avFrame2QImage(filter_ctx->filtered_frame));
                //send_frame(venc, filter_ctx->filtered_frame, out, context_stream, vst, vk_stream);
                //av_frame_unref(filter_ctx->filtered_frame);

            }
        } else {
            av_packet_unref(pkt);
        }
    }

    // ---- завершение ----
    if (aidx >= 0) {
        avcodec_send_packet(adec, NULL);
        while (avcodec_receive_frame(adec, frame) >= 0) {}

        if (swr_ready) {
            int leftover = av_audio_fifo_size(fifo);
            if (leftover > 0) {
                av_samples_set_silence(ofr->data, 0, ofr->nb_samples,
                                       enc->ch_layout.nb_channels, enc->sample_fmt);
                av_audio_fifo_read(fifo, (void**)ofr->data, leftover);

                push_audio();
            }
            //send_frame(enc, NULL, out, ost);
            send_frame(enc, NULL, out, context_stream, 0/*ost*/, vk_a_stream);
        }
    }
    if (vidx >= 0)
        //send_frame(venc, NULL, out, vst);  // сброс x264
        send_frame(venc, NULL, out, context_stream, camera_number/*vst*/, vk_stream);

    //av_write_trailer(out);
    //if (!(out->oformat->flags & AVFMT_NOFILE)) avio_closep(&out->pb);

    if(url_stream != ""){
        av_write_trailer(context_stream);
        if (!(context_stream->oformat->flags & AVFMT_NOFILE)) avio_closep(&context_stream->pb);
    }

    av_frame_free(&ofr);  av_frame_free(&vfr);
    av_packet_free(&pkt);
    av_audio_fifo_free(fifo); swr_free(&swr); sws_freeContext(sws);
    avcodec_free_context(&venc); avcodec_free_context(&vdec);
    if(venc_stream != NULL) avcodec_free_context(&venc_stream);
    avcodec_free_context(&enc); avcodec_free_context(&adec);
    avformat_close_input(&in); //avformat_free_context(out);
    emit sigStop();
}
