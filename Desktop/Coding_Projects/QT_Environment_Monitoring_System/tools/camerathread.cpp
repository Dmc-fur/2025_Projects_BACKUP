#include "camerathread.h"
#include <QDir>
#include <QDebug>
#include <QDateTime>
#include "data/QtSQLop.h"
#include <QCoreApplication>
#include <QFileInfo>


CameraThread::CameraThread(const QString& cameraName, int w, int h,const QString& saveDir, int segmentSec)
{
    this->cameraName = "video=" + cameraName;
    this->width = w;
    this->height = h;
    this->video_index = -1;
    this->isplay = false;

    saveDir_     = saveDir;
    segmentSec_  = qMax(1, segmentSec);
    framesPerSeg_= 25 * segmentSec_;      // 与编码时基 25fps 对齐（见 encodetoh264）

    avdevice_register_all();
    openVideo();
    openDecoder();

    // 获取摄像头原生分辨率 → 计算目标尺寸（不放大，限定≤1280×720，偶数对齐）
    const int nativeW = this->pCodecContext->width;
    const int nativeH = this->pCodecContext->height;
    const int kMaxW = 1280, kMaxH = 720;
    QSize tgt = computeTargetSize(nativeW, nativeH, kMaxW, kMaxH);
    if (this->width <= 0)  this->width  = tgt.width();
    if (this->height <= 0) this->height = tgt.height();

    // 初始化编码器
    toH264 = new EncodeToH264(this->width, this->height);
    toH264->setOutputDir(saveDir_);
    toH264->initEncode();

    prepareData();
}

QSize CameraThread::computeTargetSize(int srcW, int srcH, int maxW, int maxH)
{
    if (srcW <= 0 || srcH <= 0) return QSize(0,0);
    double ar = double(srcW) / srcH;
    int w = maxW, h = int(w / ar);
    if (h > maxH) { h = maxH; w = int(h * ar); }
    w &= ~1; h &= ~1;
    if (srcW <= w && srcH <= h) { w = srcW & ~1; h = srcH & ~1; }
    return QSize(w,h);
}

int CameraThread::openVideo()
{
    pFormatContext = avformat_alloc_context();

    AVInputFormat *fmt = av_find_input_format("dshow");
    int res = avformat_open_input(&pFormatContext, cameraName.toUtf8(), fmt, nullptr);


    if (res != 0) { qDebug() << "摄像头打开失败"; return -1; }

    res = avformat_find_stream_info(this->pFormatContext,nullptr);
    if (res < 0) { qDebug() << "avformat_find_stream_info fail"; return -1; }

    for (unsigned i = 0; i < pFormatContext->nb_streams; ++i) {
        if (pFormatContext->streams[i]->codec->codec_type == AVMEDIA_TYPE_VIDEO) {
            this->video_index = (int)i; break;
        }
    }
    if (video_index == -1) { qDebug() << "avformat_find_video_stream_info fail"; return -1; }
    return 0;
}

int CameraThread::openDecoder()
{
    this->pCodecContext = this->pFormatContext->streams[video_index]->codec;
    this->deocder = avcodec_find_decoder(this->pCodecContext->codec_id);
    if (!this->deocder) { qDebug() << "avcodec_find_decoder fail"; return -1; }
    int res = avcodec_open2(this->pCodecContext,this->deocder,nullptr);
    if (res != 0) { qDebug() << "avcodec_open2 fail"; return -1; }
    return 0;
}

void CameraThread::prepareData()
{
    this->pkt      = (AVPacket*)malloc(sizeof(AVPacket));
    this->pFrame   = av_frame_alloc();
    this->pFrame->width  = this->pCodecContext->width;
    this->pFrame->height = this->pCodecContext->height;
    this->pFrame->format = this->pCodecContext->pix_fmt;

    this->rgbFream = av_frame_alloc();
    this->rgbFream->width  = this->pCodecContext->width;
    this->rgbFream->height = this->pCodecContext->height;
    this->rgbFream->format = this->pCodecContext->pix_fmt;

    int numbyteRGB = avpicture_get_size(AV_PIX_FMT_RGB32,
                                        this->pCodecContext->width, this->pCodecContext->height);
    this->bufferRGB = (uint8_t *)av_malloc(numbyteRGB);
    avpicture_fill((AVPicture*)this->rgbFream, this->bufferRGB, AV_PIX_FMT_RGB32,
                   this->pCodecContext->width, this->pCodecContext->height);

    this->swsrgb = sws_getContext(
        this->pCodecContext->width,  this->pCodecContext->height,  this->pCodecContext->pix_fmt,
        this->pCodecContext->width,  this->pCodecContext->height,  AV_PIX_FMT_RGB32,
        SWS_BICUBIC, nullptr, nullptr, nullptr);

    // 目标：编码器的宽高（自适应结果），像素为 YUV420P
    this->yuvFream = av_frame_alloc();
    this->yuvFream->width  = this->width;
    this->yuvFream->height = this->height;
    this->yuvFream->format = AV_PIX_FMT_YUV420P;

    int numbyteYUV = avpicture_get_size(AV_PIX_FMT_YUV420P, this->width, this->height);
    this->bufferYUV = (uint8_t*)av_malloc(numbyteYUV);
    avpicture_fill((AVPicture*)this->yuvFream, this->bufferYUV, AV_PIX_FMT_YUV420P,
                   this->width, this->height);

    this->swsyuv = sws_getContext(
        this->pCodecContext->width,  this->pCodecContext->height,  this->pCodecContext->pix_fmt,
        this->width,                 this->height,                 AV_PIX_FMT_YUV420P,
        SWS_BICUBIC, nullptr, nullptr, nullptr);
}

void CameraThread::decodeToRGB()
{
    int imgIdx = 1;
    int framesInThisSeg = 0;

    while (true)
    {
        if (!this->isplay) { QThread::msleep(1); continue; }

        int ret = av_read_frame(pFormatContext, pkt);
        if (ret != 0) {
            // 对付临时性抖动：让出 1ms 再读
            QThread::msleep(1);
            continue;   // ← 不要 break
        }


        if (this->pkt->stream_index == video_index)
        {
            int got = 0;
            avcodec_decode_video2(this->pCodecContext, this->pFrame, &got, this->pkt);
            if (got)
            {
                // RGB32（给 UI）
                sws_scale(this->swsrgb,
                          this->pFrame->data, this->pFrame->linesize,
                          0, this->pFrame->height,
                          this->rgbFream->data, this->rgbFream->linesize);
                // YUV420P（给编码）
                sws_scale(this->swsyuv,
                          this->pFrame->data, this->pFrame->linesize,
                          0, this->pFrame->height,
                          this->yuvFream->data, this->yuvFream->linesize);

                // 编码写盘
                this->toH264->encodeFrame(this->yuvFream);
                ++framesInThisSeg;

                // UI 预览
                this->img = QImage((uchar*)bufferRGB,
                                   this->rgbFream->width, this->rgbFream->height,
                                   QImage::Format_RGB32);
                emit sendimg(this->img, imgIdx++);

                // ===== 切片：到 30s（750 帧）就换新文件 =====
                if (framesInThisSeg >= framesPerSeg_) {
                    // 1) 写本段尾帧并采集元数据（finalizeCurrentSegment，内部会 writeTailer）
                    QString absPath, startTime, endTime;
                    int durationSec = 0;
                    const bool ok = finalizeCurrentSegment(&absPath, &durationSec, &startTime, &endTime);

                    // 2) 把本段信息发给 UI（UI 线程入库 + 重启线程）
                    if (ok) {
                        emit segmentClosed(absPath, durationSec, startTime, endTime);
                    }

                    // 3) 本线程立即结束，由 UI 负责 new 新线程
                    this->isplay = false;       // 让循环条件失效
                    break;                      // 跳出 run() 的主循环
                }

            }
        }
        av_packet_unref(this->pkt);
    }

    // 结束收尾
    if (this->toH264) { this->toH264->writeTailer(); }
    avformat_close_input(&this->pFormatContext);
}

bool CameraThread::getIsplay() const { return isplay; }
void CameraThread::setIsplay(bool v) { isplay = v; }

void CameraThread::run() { decodeToRGB(); }

bool CameraThread::finalizeCurrentSegment(QString* absPath,int* durationSec,QString* startTime,QString* endTime)
{
    if (!toH264) return false;

    // 1) 停止采集循环
    this->isplay = false;
    QThread::msleep(30); // 让循环退出一次迭代，避免竞争

    // 2) 记录当前文件与帧数（writeTailer会清空路径，所以先取）
    const QString pathNow = toH264->currentFilePath();
    const int frames      = toH264->frameIndex();

    // 3) 收尾（flush + trailer + 0K自动删除）
    toH264->writeTailer();

    // 4) 若没写任何包 or 路径为空 → 视为没有有效文件
    if (pathNow.isEmpty() || !toH264->wroteAnyPacket()) return false;

    // 5) 计算元数据
    const int fps = 25;
    if (durationSec) *durationSec = qMax(0, frames / fps);

    // 通过文件名解析起始时间（yyyyMMddhhmmss.h264）
    QString start = QFileInfo(pathNow).completeBaseName(); // 去掉 .h264
    QDateTime st  = QDateTime::fromString(start, "yyyyMMddhhmmss");
    if (!st.isValid()) st = QDateTime::currentDateTime();

    if (startTime) *startTime = st.toString("yyyy-MM-dd hh:mm:ss");
    if (endTime)   *endTime   = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    if (absPath)   *absPath   = pathNow;

    return true;
}


void CameraThread::closeCapture()
{
    // 只关闭输入设备与packet，其他编码器对象维持现状
    if (pFormatContext) {
        avformat_close_input(&pFormatContext);
        pFormatContext = nullptr;
    }
    if (pkt) {
        av_packet_unref(pkt);
        // 不要 av_packet_free(pkt)，复用同一 pkt
    }
}

// 软重启 dshow 输入：先关再开，带有限次重试
bool CameraThread::reopenCapture(int retries, int sleepMs)
{
    closeCapture();

    AVInputFormat* fmt = av_find_input_format("dshow");
    int ret = -1;

    // 只加 rtbufsize，避免不兼容
    for (int i = 0; i < retries; ++i) {
        AVDictionary* inOpt = nullptr;
        av_dict_set(&inOpt, "rtbufsize", "150M", 0);

        ret = avformat_open_input(&pFormatContext,
                                  cameraName.toUtf8().constData(),
                                  fmt, &inOpt);
        av_dict_free(&inOpt);

        if (ret == 0) {
            return true;
        }
        QThread::msleep(sleepMs);
    }
    qWarning() << "[CameraThread] reopenCapture failed, ret =" << ret;
    return false;
}
