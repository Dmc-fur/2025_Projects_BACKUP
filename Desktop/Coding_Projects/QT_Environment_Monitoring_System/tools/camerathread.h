#ifndef CAMERATHREAD_H
#define CAMERATHREAD_H
#include <QThread>
#include <QImage>
#include <QString>
#include <QSize>
#include "encodetoh264.h"

extern "C"{
#include "libavcodec/avcodec.h"
#include "libavdevice/avdevice.h"
#include "libavfilter/avfilter.h"
#include "libavformat/avformat.h"
#include "libavutil/avutil.h"
#include "libswresample/swresample.h"
#include "libswscale/swscale.h"
}

class CameraThread: public QThread
{
    Q_OBJECT
public:
    // cameraName：Windows 下传友好名（内部拼 "video="）；saveDir：写盘目录；segmentSec：单段秒数（默认30s）
    CameraThread(const QString& cameraName, int w = 1920, int h = 1080,
                 const QString& saveDir = QString(), int segmentSec = 30);

    int openVideo();
    int openDecoder();
    void prepareData();
    void decodeToRGB();

    bool getIsplay() const;
    void setIsplay(bool value);

    // 退出时调用：收尾当前段，并返回元数据（成功返回 true）
    bool finalizeCurrentSegment(QString* absPath,int* durationSec,QString* startTime,QString* endTime);

protected:
    void run() override;

signals:
    void sendimg(QImage img, int index);
    // 一段写尾帧完成，线程即将结束（交给UI去重启）
    void segmentClosed(const QString& absPath,
                       int durationSec,
                       const QString& startTime,
                       const QString& endTime);

private:
    EncodeToH264 *toH264 = nullptr;
    AVFormatContext *pFormatContext = nullptr;
    int video_index = -1;
    AVCodecContext *pCodecContext = nullptr;
    AVCodec *deocder = nullptr;
    AVPacket *pkt = nullptr;
    AVFrame *pFrame = nullptr, *rgbFream = nullptr, *yuvFream = nullptr;
    SwsContext *swsrgb = nullptr, *swsyuv = nullptr;
    uint8_t *bufferRGB = nullptr, *bufferYUV = nullptr;
    QImage img;
    bool isplay = false;

    QString cameraName;   // 友好名（构造里拼 "video=" + name）
    int width = 0, height = 0;

    // === 存储与切片 ===
    QString saveDir_;
    int     segmentSec_ = 30;
    int     framesPerSeg_ = 25 * 30; // 与编码 25fps 对齐；构造时据 segmentSec_ 重算

    QSize computeTargetSize(int srcW, int srcH, int maxW, int maxH);

    bool reopenCapture(int retries = 3, int sleepMs = 80);
    void closeCapture();
};

#endif // CAMERATHREAD_H
