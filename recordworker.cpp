#include "recordworker.h"
#include "qdebug.h"

static const char* av_make_error(int errnum){
    static char str[AV_ERROR_MAX_STRING_SIZE];
    memset(str, 0, sizeof(str));
    return av_make_error_string(str, AV_ERROR_MAX_STRING_SIZE, errnum);
}

RecordWorker::RecordWorker(/*QMap<int, QList<int>> cams, QList<packet *> p,*/ QObject* parent) : QObject(parent) {

    // params = cams;
    // firstPackets = p;

}

RecordWorker::~RecordWorker(){
    emit stopped();
    //qDebug()<<"av_write_trailer = "<<av_write_trailer(outputContext);
    //avformat_free_context(outputContext);

}



void RecordWorker::start(QString out, QList<AVCodecContext*> list_context){
    qDebug()<<out<<list_context;
    AVCodecContext* a_context = list_context.at(0);
    AVCodecContext* v1_context = list_context.at(1);
    AVCodecContext* v2_context = list_context.at(2);
    AVCodecContext* v3_context = list_context.at(3);

    // int num_video_tracks = 0;
    // if(v1_context != NULL) num_video_tracks++;
    // if(v2_context != NULL) num_video_tracks++;
    // if(v3_context != NULL) num_video_tracks++;

    const char* outfn = out.toStdString().c_str();

    outputContext = NULL;
    if (avformat_alloc_output_context2(&outputContext, NULL, NULL, outfn) < 0)
        return;

    AVStream* aStream = avformat_new_stream(outputContext, NULL);
    avcodec_parameters_from_context(aStream->codecpar, a_context);
    aStream->time_base = a_context->time_base;

    if(v1_context != NULL){
        AVStream* stream = avformat_new_stream(outputContext, NULL);
        avcodec_parameters_from_context(stream->codecpar, v1_context);
        stream->time_base = v1_context->time_base;
        stream->avg_frame_rate = v1_context->framerate;
    }

    if(v2_context != NULL){
        AVStream* stream = avformat_new_stream(outputContext, NULL);
        avcodec_parameters_from_context(stream->codecpar, v2_context);
        stream->time_base = v2_context->time_base;
        stream->avg_frame_rate = v2_context->framerate;
    }

    if(v3_context != NULL){
        AVStream* stream = avformat_new_stream(outputContext, NULL);
        avcodec_parameters_from_context(stream->codecpar, v3_context);
        stream->time_base = v3_context->time_base;
        stream->avg_frame_rate = v3_context->framerate;
    }

    if (!(outputContext->oformat->flags & AVFMT_NOFILE))
        if (avio_open(&outputContext->pb, outfn, AVIO_FLAG_WRITE) < 0) {
            fprintf(stderr, "avio_open\n");
            return;
        }
    av_dump_format(outputContext, -1, outfn, 1);
    if (avformat_write_header(outputContext, NULL) < 0) {
        fprintf(stderr, "header\n");
        avformat_free_context(outputContext);
        return;
    }
    isRecord = true;

    // QByteArray ba = url.toUtf8();
    // const char* file = ba.constData();
    // avformat_alloc_output_context2(&outputContext, NULL, "mp4", file);
    // if (!outputContext) {
    //     qDebug()<<"Could not deduce output format from file extension: using MPEG.";
    // }

    //addNewAudioStream(outputContext);

    // QList<int> list = params.value(1);
    // firstKeyFrames.clear();
    // int numTracks = 0;
    // if(!list.isEmpty()){
    //     addNewVideoStream(outputContext, list, ++numTracks);
    //     tracks.insert(1, numTracks);
    //     firstKeyFrames.insert(numTracks, 0);
    // }
    // list = params.value(2);
    // if(!list.isEmpty()){
    //     addNewVideoStream(outputContext, list, ++numTracks);
    //     tracks.insert(2, numTracks);
    //     firstKeyFrames.insert(numTracks, 0);
    // }
    // list = params.value(3);
    // if(!list.isEmpty()){
    //     addNewVideoStream(outputContext, list, ++numTracks);
    //     tracks.insert(3, numTracks);
    //     firstKeyFrames.insert(numTracks, 0);
    // }

    //addNewVideoStream(outputContext, 0);

//     if (!(outputContext->oformat->flags & AVFMT_NOFILE)) {
//         int ret = avio_open(&outputContext->pb, file, AVIO_FLAG_WRITE);
//         if (ret < 0) {
//             qDebug()<<"Could not open output file '%s'"<<file;
//         }
//     }
//     av_dump_format(outputContext, 0, file, 1);
//     int ret = avformat_write_header(outputContext, NULL);
//     if (ret < 0) {
//         qDebug()<<"Error avformat_write_header\n"<<av_make_error(ret);
//     }
//     emit started();
// }

// void RecordWorker::setAvailableCams(){

}

void RecordWorker::stop()
{
    qDebug()<<"stop";
    isRecord = false;
    qDebug()<<"av_write_trailer = "<<av_write_trailer(outputContext);
    if (!(outputContext->oformat->flags & AVFMT_NOFILE))
            avio_closep(&outputContext->pb);
    avformat_free_context(outputContext);
}

void RecordWorker::packetHandler(AVPacket *p){


    //AVPacket* pkt = av_packet_alloc();
    //pkt = p;
    qDebug()<<"handler"<<p->stream_index;


    if(isRecord){
            if(p->stream_index == 0){
                p->pts = p->pts - start_a_pts;
                p->dts = p->pts;
                //av_packet_rescale_ts(p, encoder_context->time_base, vStream->time_base);
            }
            else if(p->stream_index == 1){
                p->pts = p->pts - start_v1_pts;
                p->dts = p->pts;
            }
            else if(p->stream_index == 2){
                p->pts = p->pts - start_v2_pts;
                p->dts = p->pts;
            }
            else{
                p->pts = p->pts - start_v3_pts;
                p->dts = p->pts;
            }
        av_interleaved_write_frame(outputContext, p);
    }
    else{
        if(p->stream_index == 0)
            start_a_pts = p->pts;
        else if(p->stream_index == 1)
            start_v1_pts = p->pts;
        else if(p->stream_index == 2)
            start_v2_pts = p->pts;
        else
            start_v3_pts = p->pts;
    }
    av_packet_free(&p);
        // // pPacket->dts = pPacket->pts;

        // // pPacket->stream_index = tracks.value(track);

        // if(int ret = av_interleaved_write_frame(outputContext, p) != 0)
        //     qDebug()<<"av_interleaved_write_frame error"<<ret;

        // //av_packet_unref(pPacket);

}

int RecordWorker::addNewVideoStream(AVFormatContext * context, /*QList<int> parameters,*/ int track)
{
    // AVStream* stream = avformat_new_stream(context, NULL);
    // if (!stream) {
    //     qDebug()<<"Failed allocating output stream";
    //     return -1;
    // }

    // AVCodecParameters* codecpar = avcodec_parameters_alloc();

    // codecpar->width = 1920;
    // codecpar->height = 1080;
    // codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    // codecpar->codec_tag = 0;
    // codecpar->codec_id = AV_CODEC_ID_H264;
    // codecpar->framerate = AVRational{30, 1};
    // codecpar->bit_rate = 6000000;

    // stream->id = track;
    // stream->time_base = AVRational{1, 90000};
    // stream->avg_frame_rate = AVRational{30, 1};

    // int ret = avcodec_parameters_copy(stream->codecpar, codecpar);
    // if (ret < 0) {
    //     qDebug()<<"Failed to copy codec parameters\n"<<ret;
    //     qDebug()<<av_make_error(ret);
    //     return -1;
    // }
 return 0;
}

int RecordWorker::addNewAudioStream(AVFormatContext * context)
{
    // AVStream* stream = avformat_new_stream(context, NULL);
    // if (!stream) {
    //     qDebug()<<"Failed allocating output stream\n";
    //     return -1;
    // }

    // AVCodecParameters* codecpar = avcodec_parameters_alloc();

    // codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
    // codecpar->codec_tag = 0;
    // codecpar->codec_id = AV_CODEC_ID_AAC;
    // codecpar->ch_layout = AV_CHANNEL_LAYOUT_MONO;
    // codecpar->ch_layout.nb_channels = 1;
    // codecpar->sample_rate = 44100;
    // codecpar->bit_rate = 128000;
    // codecpar->format = AV_SAMPLE_FMT_FLTP;
    // codecpar->profile = 1;

    // codecpar->frame_size = 7168;

    // stream->id = 0;
    // stream->time_base = AVRational{1, 90000};//

    // codecpar->extradata_size = 2;
    // codecpar->extradata = (uint8_t*)malloc(2);
    // uint8_t *pExtradata = codecpar->extradata;
    // pExtradata[0] = 0x12;
    // pExtradata[1] = 0x8;

    // int ret = avcodec_parameters_copy(stream->codecpar, codecpar);
    // if (ret < 0) {
    //     qDebug()<<"Failed to copy codec parameters\n"<<ret;
    //     qDebug()<<av_make_error(ret);
    //     //goto end;
    //     return -1;
    // }
    return 0;
}
