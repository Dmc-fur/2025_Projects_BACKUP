#include "PlayThread.h"
#include <QDebug>

PlayThread::PlayThread(QString videoPath, QObject *parent)
    : QThread(parent), videoPath(std::move(videoPath))
{
    av_register_all();
}

PlayThread::~PlayThread()
{
//    cleanup();
}

void PlayThread::setPaused(bool p)
{
    {
        QMutexLocker lk(&mutex_);
        paused_.store(p, std::memory_order_relaxed);
        if (!p) cond_.wakeAll(); // 恢复播放时唤醒
    }
}

void PlayThread::setPlaybackRate(double r)
{
    if (r <= 0) r = 1.0;
    rate_.store(r, std::memory_order_relaxed);
}

void PlayThread::requestSeekMs(qint64 ms)
{
    if (ms < 0) ms = 0;
    seekMs_.store(ms, std::memory_order_relaxed);
    // 若当前处于暂停，也需要唤醒一次以便尽快处理 seek
    cond_.wakeAll();
}

void PlayThread::run()  // --------- 原本的解码放这里会出问题，这个给ai跑过，改了一通 然后能用了 ---------
{
    qDebug() << "[PlayThread] run() begin | path =" << videoPath;

    // 1) 打开输入
    fmtCtx = avformat_alloc_context();
    if (!fmtCtx) { emit errorOccured("avformat_alloc_context fail"); return; }

    if (avformat_open_input(&fmtCtx, videoPath.toUtf8(), nullptr, nullptr) != 0) {
        emit errorOccured("avformat_open_input fail");
        return;
    }
    if (avformat_find_stream_info(fmtCtx, nullptr) < 0) {
        emit errorOccured("avformat_find_stream_info fail");
        return;
    }

    // 2) 找视频流
    for (unsigned int i = 0; i < fmtCtx->nb_streams; ++i) {
        if (fmtCtx->streams[i]->codec->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoIndex = static_cast<int>(i);
            break;
        }
    }
    if (videoIndex == -1) { emit errorOccured("no video stream"); return; }

    // 3) 打开解码器
    codecCtx = fmtCtx->streams[videoIndex]->codec;
    decoder  = avcodec_find_decoder(codecCtx->codec_id);
    if (!decoder) { emit errorOccured("avcodec_find_decoder fail"); return; }
    if (avcodec_open2(codecCtx, decoder, nullptr) < 0) {
        emit errorOccured("avcodec_open2 fail");
        return;
    }

    qDebug() << "[PlayThread] codec opened | codec_id =" << codecCtx->codec_id
             << "| size =" << codecCtx->width << "x" << codecCtx->height;

    // 4) 分配帧/包
    pkt      = av_packet_alloc();
    frame    = av_frame_alloc();
    rgbFrame = av_frame_alloc();
    if (!pkt || !frame || !rgbFrame) { emit errorOccured("alloc fail"); return; }

    // 输出缓冲延迟分配
    uint8_t *dstData[4] = { nullptr, nullptr, nullptr, nullptr };
    int      dstLinesize[4] = { 0, 0, 0, 0 };
    int outW = 0, outH = 0;
    AVPixelFormat outFmt = AV_PIX_FMT_RGB32;
    AVPixelFormat lastSrcFmt = AV_PIX_FMT_NONE;

    emit opened(codecCtx->width, codecCtx->height);

    // 时间基和软时钟
    AVStream *st = fmtCtx->streams[videoIndex];
    const AVRational tb = st->time_base;
    const double tb_ms = av_q2d(tb) * 1000.0;

    // 计算总时长（毫秒）
    qint64 durationMs = 0;
    if (st->duration > 0) {
        durationMs = static_cast<qint64>(st->duration * tb_ms);
    } else if (fmtCtx->duration > 0) {
        durationMs = static_cast<qint64>(fmtCtx->duration / 1000); // AV_TIME_BASE = 1e6
    }
    emit durationKnown(durationMs);

    double fallbackFps = (st->avg_frame_rate.num > 0 && st->avg_frame_rate.den > 0)
                       ? av_q2d(st->avg_frame_rate)
                       : (codecCtx->framerate.num > 0 && codecCtx->framerate.den > 0
                          ? av_q2d(codecCtx->framerate) : 25.0);
    const int fallbackFrameMs = (fallbackFps > 0.1) ? int(1000.0 / fallbackFps) : 40;

    QElapsedTimer wallClock;
    wallClock.start();
    int64_t startPts = AV_NOPTS_VALUE;

    // 5) 读帧解码 → 转换 → 发图像
    int frameCount = 0;
    while (!isInterruptionRequested() && av_read_frame(fmtCtx, pkt) == 0) {

        // 处理可能的 seek 请求：在取包后立即检查
        qint64 wantSeek = seekMs_.load(std::memory_order_relaxed);
        if (wantSeek >= 0) {
            // 将毫秒转换为以 tb 为单位的 pts
            int64_t targetPts = (int64_t)(wantSeek / tb_ms);
            if (av_seek_frame(fmtCtx, videoIndex, targetPts, AVSEEK_FLAG_BACKWARD) >= 0) {
                avcodec_flush_buffers(codecCtx);
                startPts = AV_NOPTS_VALUE;     // 重新基准
                wallClock.restart();           // 重置软时钟
            } else {
                qWarning() << "[PlayThread] seek failed at ms =" << wantSeek;
            }
            av_packet_unref(pkt);              // 丢弃当前包，重新读
            seekMs_.store(-1, std::memory_order_relaxed);
            continue;
        }

        if (pkt->stream_index == videoIndex) {
            int got = 0;
            avcodec_decode_video2(codecCtx, frame, &got, pkt);
            if (got) {
                const int curSrcW = frame->width  > 0 ? frame->width  : codecCtx->width;
                const int curSrcH = frame->height > 0 ? frame->height : codecCtx->height;
                const AVPixelFormat curSrcFmt = (frame->format >= 0) ?
                        static_cast<AVPixelFormat>(frame->format) : codecCtx->pix_fmt;

                // 按需重建缓冲和 sws
                bool needRecreate = (!swsCtx || curSrcW != outW || curSrcH != outH || curSrcFmt != lastSrcFmt);
                if (needRecreate) {
                    if (swsCtx) { sws_freeContext(swsCtx); swsCtx = nullptr; }
                    if (dstData[0]) { av_freep(&dstData[0]); }

                    outW = curSrcW;
                    outH = curSrcH;
                    lastSrcFmt = curSrcFmt;

                    int bufSize = av_image_alloc(dstData, dstLinesize, outW, outH, outFmt, 32);
                    if (bufSize < 0) { emit errorOccured("av_image_alloc fail"); break; }

                    swsCtx = sws_getCachedContext(nullptr,
                                                  curSrcW, curSrcH, curSrcFmt,
                                                  outW,   outH,   outFmt,
                                                  SWS_BICUBIC, nullptr, nullptr, nullptr);
                    if (!swsCtx) { emit errorOccured("sws_getContext fail"); break; }

                    qDebug() << "[PlayThread] reconfigure sws/buffer | size =" << outW << "x" << outH;
                }

                // —— 节流逻辑：根据 PTS 控速（引入倍速）
                int64_t pts = (frame->best_effort_timestamp != AV_NOPTS_VALUE)
                                ? frame->best_effort_timestamp : frame->pts;
                if (pts != AV_NOPTS_VALUE && startPts == AV_NOPTS_VALUE) {
                    startPts = pts;
                    wallClock.restart();
                }

                int targetMs = 0;
                if (pts != AV_NOPTS_VALUE && startPts != AV_NOPTS_VALUE) {
                    targetMs = int((pts - startPts) * tb_ms);
                } else {
                    targetMs = fallbackFrameMs * frameCount;
                }

                // 根据倍速缩放软时钟：把“已过墙钟时间 × 倍速”与目标时间对齐
                double rate = rate_.load(std::memory_order_relaxed);
                if (rate <= 0) rate = 1.0;
                auto nowScaled = int(wallClock.elapsed() * rate);

                while (!isInterruptionRequested() && nowScaled + 1 < targetMs)
                {
                    // 暂停：在等待时间片期间也要响应
                    {
                        QMutexLocker lk(&mutex_);
                        while (paused_.load(std::memory_order_relaxed) && !isInterruptionRequested()) {
                            cond_.wait(&mutex_, 50); // 周期性醒来以响应中断/seek
                        }
                    }
                    int delta = targetMs - nowScaled;
                    if (delta > 10) delta = 10;
                    QThread::msleep(delta);
                    nowScaled = int(wallClock.elapsed() * rate_.load(std::memory_order_relaxed));
                }

                // 输出前再次检查暂停，保证画面停住
                {
                    QMutexLocker lk(&mutex_);
                    while (paused_.load(std::memory_order_relaxed) && !isInterruptionRequested()) {
                        cond_.wait(&mutex_, 100);
                    }
                }

                // 转换
                sws_scale(swsCtx, frame->data, frame->linesize, 0, curSrcH, dstData, dstLinesize);

                QImage img(dstData[0], outW, outH, dstLinesize[0], QImage::Format_RGB32);
                emit frameReady(img.copy());

                // 进度上报：用 targetMs 作为当前位置
                emit positionChanged(targetMs);

                ++frameCount;
                if (frameCount % 100 == 0) {
                    qDebug() << "[PlayThread] decoded frames =" << frameCount;
                }
            }
        }
        av_packet_unref(pkt);
    }

    if (dstData[0]) { av_freep(&dstData[0]); }

    emit finished();
    cleanup();
    qDebug() << "[PlayThread] run() end";
}

//void PlayThread::cleanup()
//{
//    // 清理解码相关对象
//    if (fmtCtx) { avformat_close_input(&fmtCtx); fmtCtx = nullptr; }
//    if (codecCtx) { avcodec_close(codecCtx); codecCtx = nullptr; }
//    if (pkt) { av_packet_free(&pkt); pkt = nullptr; }
//    if (frame) { av_frame_free(&frame); }      // 内部会置空
//    if (rgbFrame) { av_frame_free(&rgbFrame); }
//    if (bufferRGB) { av_free(bufferRGB); bufferRGB = nullptr; }
//    if (swsCtx) { sws_freeContext(swsCtx); swsCtx = nullptr; }
//    videoIndex = -1;
//}

void PlayThread::cleanup()
{
    // ★ 先关解码器，再关输入（避免二次释放）
    if (codecCtx) { avcodec_close(codecCtx); codecCtx = nullptr; }
    if (fmtCtx)   { avformat_close_input(&fmtCtx); fmtCtx = nullptr; }

    if (pkt)      { av_packet_free(&pkt);    pkt = nullptr; }
    if (frame)    { av_frame_free(&frame);               }  // 内部会置空
    if (rgbFrame) { av_frame_free(&rgbFrame);            }
    if (bufferRGB){ av_free(bufferRGB); bufferRGB = nullptr; }
    if (swsCtx)   { sws_freeContext(swsCtx); swsCtx = nullptr; }

    videoIndex = -1;
}

