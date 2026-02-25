#ifndef PLAYTHREAD_H
#define PLAYTHREAD_H

#include <QThread>
#include <QImage>
#include <QString>
#include <QElapsedTimer>
#include <QMutex>
#include <QWaitCondition>
#include <atomic>

extern "C"
{
    #include "libavcodec/avcodec.h"      // 编解码库，最重要的模块之一
    #include "libavdevice/avdevice.h"    // 输入输出设备库；读取摄像头的
    #include "libavfilter/avfilter.h"    // 音视频滤镜库；进行音视频处理与编辑
    #include "libavformat/avformat.h"    // 文件格式和协议库
    #include "libavutil/avutil.h"        // 音视频处理
    #include "libswresample/swresample.h"// 音频重采样
    #include "libswscale/swscale.h"      // 图像进行格式转换

    #include "libavutil/imgutils.h"
}

/**
 * @brief PlayThread
 * 简单视频解码线程：使用 FFmpeg 解码视频并输出 QImage 帧
 * 主线程通过连接信号获取图像并刷新界面
 */
class PlayThread : public QThread
{
    Q_OBJECT
public:
    explicit PlayThread(QString videoPath, QObject *parent=nullptr);
    ~PlayThread();

    // 播放控制
    void setPaused(bool p);             // 暂停/恢复
    void setPlaybackRate(double r);     // 倍速（仅影响节流，不影响解码正确性）
    void requestSeekMs(qint64 ms);      // 请求跳转到距开头的毫秒位置

    QWaitCondition cond_;

signals:
    void opened(int w, int h);           // 打开视频成功
    void frameReady(const QImage &img);  // 每帧输出
    void finished();                     // 视频播放结束
    void errorOccured(const QString &msg);

    // 进度相关：duration 在打开成功后尽快发一次；position 每帧或节流后更新
    void durationKnown(qint64 durationMs);
    void positionChanged(qint64 posMs);

protected:
    void run() override;                 // 线程主体

private:
    QString videoPath;   // 视频文件路径
    int videoIndex = -1; // 视频流索引

    // FFmpeg 上下文
    AVFormatContext *fmtCtx = nullptr;
    AVCodecContext  *codecCtx = nullptr;
    const AVCodec   *decoder  = nullptr;
    AVPacket        *pkt      = nullptr;
    AVFrame         *frame    = nullptr;
    AVFrame         *rgbFrame = nullptr;

    // RGB 缓冲区和像素转换
    uint8_t    *bufferRGB = nullptr;
    SwsContext *swsCtx    = nullptr;

    // 播放控制同步
    QMutex mutex_;
    std::atomic_bool   paused_{false};
    std::atomic<double> rate_{1.0};
    std::atomic<qint64> seekMs_{-1};   // -1 表示无待处理的 seek

    void cleanup();      // 清理资源
};

#endif // PLAYTHREAD_H
