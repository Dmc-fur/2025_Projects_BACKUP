// livecameratile.cpp —— VideoWall 通道1的实时监控预览
#include "livecameratile.h"
#include <QVBoxLayout>
#include <QSettings>
#include <QDir>
#include <QPixmap>
#include <QCoreApplication>
#include <QFileInfo>

LiveCameraTile::LiveCameraTile(QWidget* parent)
    : QWidget(parent)
{
    // ===== 界面布局 =====
    view_ = new QLabel(this);
    //view_->setAlignment(Qt::AlignCenter);
    view_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    view_->setText(QStringLiteral("实时监控未启动"));
    view_->setMinimumSize(640, 360);
    view_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(6,6,6,6);
    lay->addWidget(view_, 1);

    initCameraThread();
}

LiveCameraTile::~LiveCameraTile()
{
    if (thread_) {
        thread_->setIsplay(false);
        thread_->quit();
        thread_->wait();
        delete thread_;
        thread_ = nullptr;
    }
}

void LiveCameraTile::initCameraThread()
{
    // 读取配置
    const QString ini = QString::fromUtf8(CONFIG_INI_PATH);
    QSettings st(ini, QSettings::IniFormat);

    const QString videoDir = st.value("paths/video_dir", QDir::toNativeSeparators("./bin/videos")).toString();
    intervalSec_  = st.value("capture/interval_sec", 30).toInt();
    const int camIndex = st.value("capture/camera_index", 0).toInt();

    const auto cams = QCameraInfo::availableCameras();
    if (camIndex >= 0 && camIndex < cams.size())
        camName_ = cams.at(camIndex).description();
    if (camName_.isEmpty() && !cams.isEmpty())
        camName_ = cams.first().description();

    outDir_ = videoDir.isEmpty() ? QDir::toNativeSeparators("./bin/videos") : videoDir;
    QDir().mkpath(outDir_);

    // === 启动 CameraThread ===
    thread_ = new CameraThread(camName_, /*w*/0, /*h*/0, outDir_, intervalSec_);
    connect(thread_, &CameraThread::sendimg, this, &LiveCameraTile::onFrame);

    // ★ 关键：接收一段完成信号 → 入库 + 硬重启线程
    connect(thread_, &CameraThread::segmentClosed,
            this,   &LiveCameraTile::onSegmentClosed,
            Qt::QueuedConnection);

    thread_->setIsplay(true);
    thread_->start();
}

void LiveCameraTile::restartCameraThread()
{
    if (!thread_) return;

    // 1) 停掉旧线程
    thread_->setIsplay(false);
    thread_->requestInterruption();
    thread_->quit();
    thread_->wait(500);
    delete thread_;
    thread_ = nullptr;

    // 2) 新建并启动
    thread_ = new CameraThread(camName_, /*w*/0, /*h*/0, outDir_, intervalSec_);
    connect(thread_, &CameraThread::sendimg, this, &LiveCameraTile::onFrame);
    connect(thread_, &CameraThread::segmentClosed,
            this,   &LiveCameraTile::onSegmentClosed,
            Qt::QueuedConnection);
    thread_->setIsplay(true);
    thread_->start();
}

void LiveCameraTile::onSegmentClosed(const QString& absPath,
                                     int durationSec,
                                     const QString& startTime,
                                     const QString& endTime)
{
    // ★ 入库：UI 线程执行，不涉跨线程 SQLite（稳）
    if (!absPath.isEmpty() && durationSec > 0) {
        const QFileInfo fi(absPath);
        const QDir  bin(QCoreApplication::applicationDirPath());
        const QString rel = bin.relativeFilePath(absPath);
        const QString name = fi.fileName();

        if (QtSQLop::open()) {
            if (!QtSQLop::insertVideoInfo(1, name, rel, durationSec, startTime, endTime)) {
                qWarning() << "[LiveCameraTile] insertVideoInfo failed:" << QtSQLop::lastError();
            }
        } else {
            qWarning() << "[LiveCameraTile] DB open failed:" << QtSQLop::lastError();
        }
    }

    // ★ 硬重启采集线程，开启下一段
    restartCameraThread();
}


bool LiveCameraTile::finalizeAndInsertToDb(int deviceId)
{
    if (!thread_) return true;

    QString absPath, start, end;
    int duration = 0;
    if (!thread_->finalizeCurrentSegment(&absPath, &duration, &start, &end)) {
        return true; // 没有有效片段，无需入库
    }

    // 检查文件是否 >0KB（多重保险；EncodeToH264已会删除0K文件）
    QFileInfo fi(absPath);
    if (!fi.exists() || fi.size() <= 0) return true;

    // 转为相对 bin（可执行文件目录）
    const QDir  bin(QCoreApplication::applicationDirPath());
    const QString rel = bin.relativeFilePath(absPath);
    const QString name = fi.fileName();

    if (!QtSQLop::open()) return false;

    // INSERT video_info（QtSQLop 中新的 API）
    const bool ok = QtSQLop::insertVideoInfo(
        deviceId, name, rel, duration, start, end
    );

    if (!ok) qWarning() << "[LiveCameraTile] insertVideoInfo failed:" << QtSQLop::lastError();
    return ok;
}

void LiveCameraTile::setPreviewPaused(bool paused)
{
    previewPaused_ = paused;
    if (previewPaused_) {
        view_->clear();            // 清一次画面，视觉上“停住”
        view_->update();
    }
}

void LiveCameraTile::onFrame(const QImage& img, int)
{
    if (previewPaused_) return;    // ★ 预览被暂停时直接丢帧（录制不受影响）
    if (img.isNull()) return;

    QPixmap px = QPixmap::fromImage(img).scaled(
        view_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    view_->setPixmap(px);
}
