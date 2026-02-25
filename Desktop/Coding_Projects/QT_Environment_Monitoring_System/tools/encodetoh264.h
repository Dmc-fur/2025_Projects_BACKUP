// 支持指定输出目录与空文件自动清理
#ifndef ENCODETOH264_H
#define ENCODETOH264_H

extern "C" {
#include "libavcodec/avcodec.h"
#include "libavdevice/avdevice.h"
#include "libavfilter/avfilter.h"
#include "libavformat/avformat.h"
#include "libavutil/avutil.h"
#include "libswresample/swresample.h"
#include "libswscale/swscale.h"
}

#include <QString>

class EncodeToH264
{
public:
    // 可指定编码尺寸；输出目录稍后由 setOutputDir() 指定
    EncodeToH264(int width = 800, int height = 368);
    ~EncodeToH264();

    void setOutputDir(const QString& dir);   // 设置输出目录（必须可写）
    void initEncode();                       // 打开一个“新分段文件”（时间戳命名）
    void encodeFrame(AVFrame* yuvFrame);     // 编码一帧（YUV420P）
    void writeTailer();                      // 收尾并关闭当前文件（会在析构时兜底调用）
    QString currentFilePath() const;
    int     frameIndex() const;       // 已编码帧数
    bool    wroteAnyPacket() const;   // 是否写过任何包（可判断是否0K）


private:
    AVFormatContext *pFormatContext = nullptr;
    AVStream        *newStream      = nullptr;
    AVPacket        *pkt            = nullptr;
    AVCodecContext  *pCodecContext  = nullptr;
    const AVCodec   *encoder        = nullptr;
    int frame_index_ = 0;

    int width = 0, height = 0;

    // ===  输出路径与状态 ===
    QString outputDir_;
    QString currentFilePath_;   // 记录本段文件名（用于空包删除）
    bool    wroteAnyPacket_ = false;

    void freeContexts();        // 极限兜底清理
};

#endif // ENCODETOH264_H
