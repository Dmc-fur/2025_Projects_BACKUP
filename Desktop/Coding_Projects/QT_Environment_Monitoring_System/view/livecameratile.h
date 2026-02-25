// livecameratile.h —— VideoWall 通道1的实时监控预览
#ifndef LIVECAMERATILE_H
#define LIVECAMERATILE_H

#include <QWidget>
#include <QLabel>
#include <QCameraInfo>
#include "tools/camerathread.h"
#include "data/QtSQLop.h"

class LiveCameraTile : public QWidget
{
    Q_OBJECT
public:
    explicit LiveCameraTile(QWidget* parent = nullptr);
    ~LiveCameraTile();

    // 退出前调用：同步收尾并把有效视频写入 DB
    bool finalizeAndInsertToDb(int deviceId = 1);

    // ★ 只暂停/恢复“预览刷新”（不影响 CameraThread 的录制）
    void setPreviewPaused(bool paused);

private slots:
    void onFrame(const QImage& img, int index);
    void onSegmentClosed(const QString& absPath,
                         int durationSec,
                         const QString& startTime,
                         const QString& endTime);

private:
    QLabel*       view_   = nullptr;
    CameraThread* thread_ = nullptr;

    bool          previewPaused_ = false;   // ★  仅控制 onFrame 刷新

    void initCameraThread();   // 启动实时监控线程

    QString camName_;
    QString outDir_;
    int     intervalSec_ = 30;
    void restartCameraThread(); // 硬重启
};

#endif // LIVECAMERATILE_H
