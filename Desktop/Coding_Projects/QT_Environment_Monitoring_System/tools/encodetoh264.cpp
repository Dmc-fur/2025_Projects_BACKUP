#include "encodetoh264.h"
#include <QDebug>
#include <QDateTime>
#include <QDir>
#include <QFile>

static inline QString ff_err2str_qt(int err) {
    char buf[128] = {0};
    av_strerror(err, buf, sizeof(buf));
    return QString::fromUtf8(buf);
}

EncodeToH264::EncodeToH264(int w, int h)
    : width(w), height(h)
{
    av_register_all();                 // 兼容旧版 FFmpeg
    pkt = av_packet_alloc();
    if (!pkt) qWarning() << "[EncodeToH264] av_packet_alloc failed";
}

EncodeToH264::~EncodeToH264()
{
    writeTailer();
    if (pkt) av_packet_free(&pkt);
}

void EncodeToH264::setOutputDir(const QString& dir)
{
    outputDir_ = dir;
}

void EncodeToH264::initEncode()
{
    // 先确保上一个文件收尾
    writeTailer();

    // ===== 计算输出路径（时间戳命名） =====
    const QString base = QDateTime::currentDateTime().toString("yyyyMMddhhmmss") + ".h264";
    QDir().mkpath(outputDir_.isEmpty() ? "." : outputDir_);
    currentFilePath_ = outputDir_.isEmpty() ? base : (QDir(outputDir_).filePath(base));
    wroteAnyPacket_  = false;  // 新段开始

    // 1) 依据后缀猜容器
    AVOutputFormat *outformat = av_guess_format(nullptr, currentFilePath_.toUtf8().constData(), nullptr);
    if (!outformat) { qWarning() << "av_guess_format fail"; return; }

    // 2) 分配封装上下文
    pFormatContext = avformat_alloc_context();
    if (!pFormatContext) { qWarning() << "avformat_alloc_context fail"; return; }
    pFormatContext->oformat = outformat;

    // 3) 打开 IO
    int res = avio_open(&pFormatContext->pb, currentFilePath_.toUtf8().constData(), AVIO_FLAG_WRITE);
    if (res < 0) { qWarning() << "avio_open fail:" << ff_err2str_qt(res); freeContexts(); return; }

    // 4) 新建视频流
    newStream = avformat_new_stream(pFormatContext, nullptr);
    if (!newStream) { qWarning() << "avformat_new_stream fail"; freeContexts(); return; }

    // 5) 配置编码器上下文
    pCodecContext = newStream->codec;
    pCodecContext->codec_type   = AVMEDIA_TYPE_VIDEO;
    pCodecContext->codec_id     = outformat->video_codec;     // H.264
    pCodecContext->pix_fmt      = AV_PIX_FMT_YUV420P;
    pCodecContext->width        = width;
    pCodecContext->height       = height;
    pCodecContext->time_base    = AVRational{1, 25};
    pCodecContext->framerate    = AVRational{25, 1};
    pCodecContext->bit_rate     = 400000;
    pCodecContext->gop_size     = 10;
    pCodecContext->max_b_frames = 0;
    pCodecContext->qmin = 10; pCodecContext->qmax = 51;
    newStream->time_base      = pCodecContext->time_base;
    newStream->avg_frame_rate = pCodecContext->framerate;

    if (pFormatContext->oformat->flags & AVFMT_GLOBALHEADER) {
        pCodecContext->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    // 6) 找并开编码器
    encoder = avcodec_find_encoder(pCodecContext->codec_id);
    if (!encoder) { qWarning() << "avcodec_find_encoder fail"; freeContexts(); return; }
    res = avcodec_open2(pCodecContext, encoder, nullptr);
    if (res != 0) { qWarning() << "avcodec_open2 fail:" << ff_err2str_qt(res); freeContexts(); return; }

    // 7) 写文件头
    res = avformat_write_header(pFormatContext, nullptr);
    if (res < 0) { qWarning() << "avformat_write_header fail:" << ff_err2str_qt(res); freeContexts(); return; }

    frame_index_ = 0;
    qDebug() << "[EncodeToH264] start segment:" << currentFilePath_;
}

void EncodeToH264::encodeFrame(AVFrame *yuvFrame)
{
    if (!pCodecContext || !pFormatContext || !newStream || !yuvFrame) return;

    yuvFrame->pts = frame_index_++;  // 0,1,2,...

    int res = avcodec_send_frame(pCodecContext, yuvFrame);
    if (res < 0) return;

    const AVRational tb_stream = newStream->time_base;
    const AVRational tb_codec  = pCodecContext->time_base;

    while (true) {
        res = avcodec_receive_packet(pCodecContext, pkt);
        if (res == AVERROR(EAGAIN) || res == AVERROR_EOF) break;
        if (res < 0) break;

        pkt->stream_index = newStream->index;
        av_packet_rescale_ts(pkt, tb_codec, tb_stream);
        if (av_interleaved_write_frame(pFormatContext, pkt) == 0) {
            wroteAnyPacket_ = true;    // ★ 有真实写入
        }
        av_packet_unref(pkt);
    }
}

void EncodeToH264::writeTailer()
{
    if (!pCodecContext || !pFormatContext) return;

    // flush
    int res = avcodec_send_frame(pCodecContext, nullptr);
    if (res >= 0) {
        const AVRational tb_stream = newStream->time_base;
        const AVRational tb_codec  = pCodecContext->time_base;
        while (true) {
            res = avcodec_receive_packet(pCodecContext, pkt);
            if (res == AVERROR(EAGAIN) || res == AVERROR_EOF) break;
            if (res < 0) break;
            pkt->stream_index = newStream->index;
            av_packet_rescale_ts(pkt, tb_codec, tb_stream);
            if (av_interleaved_write_frame(pFormatContext, pkt) == 0) {
                wroteAnyPacket_ = true;
            }
            av_packet_unref(pkt);
        }
    }

    av_write_trailer(pFormatContext);
    if (pFormatContext->pb) avio_closep(&pFormatContext->pb);

    // 释放
    avcodec_close(pCodecContext);
    avformat_free_context(pFormatContext);
    pCodecContext = nullptr;
    pFormatContext = nullptr;
    newStream = nullptr; encoder = nullptr;

    // ★ 若没写任何包，删除 0K 空文件
    if (!currentFilePath_.isEmpty() && !wroteAnyPacket_) {
        QFile::remove(currentFilePath_);
        qDebug() << "[EncodeToH264] remove empty file:" << currentFilePath_;
    }
    currentFilePath_.clear();
}

void EncodeToH264::freeContexts()
{
    if (pFormatContext) {
        if (pFormatContext->pb) avio_closep(&pFormatContext->pb);
        avformat_free_context(pFormatContext);
        pFormatContext = nullptr;
    }
    if (pCodecContext) {
        avcodec_close(pCodecContext);
        pCodecContext = nullptr;
    }
    newStream = nullptr; encoder = nullptr;
}

QString EncodeToH264::currentFilePath() const { return currentFilePath_; }
int     EncodeToH264::frameIndex()     const { return frame_index_; }
bool    EncodeToH264::wroteAnyPacket() const { return wroteAnyPacket_; }
