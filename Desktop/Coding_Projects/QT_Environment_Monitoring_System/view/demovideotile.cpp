#include "demovideotile.h"
#include <QVBoxLayout>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QMediaPlaylist>
#include <QFileInfo>
#include <QLabel>
#include <QUrl>

DemoVideoTile::DemoVideoTile(const QString& file, QWidget* parent)
    : QWidget(parent)
{
    QVBoxLayout* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0,0,0,0);
    lay->setSpacing(0);

    video_ = new QVideoWidget(this);
    video_->setAspectRatioMode(Qt::KeepAspectRatioByExpanding);              // 充满并可裁边
    video_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    playlist_ = new QMediaPlaylist(this);
    if (QFileInfo::exists(file)) {
        playlist_->addMedia(QUrl::fromLocalFile(file));
    } else {
        // 找不到素材就保持空列表，不报错
    }
    playlist_->setPlaybackMode(QMediaPlaylist::Loop);

    player_ = new QMediaPlayer(this);
    player_->setPlaylist(playlist_);
    player_->setVideoOutput(video_);
    player_->setMuted(true);
    player_->setVolume(0);

    lay->addWidget(video_, 1);

    // 默认开播；注意：进入“回放页”会通过 stopAndRelease() 暂停
    player_->play();
}

DemoVideoTile::~DemoVideoTile() {
    // Qt 会依次析构子对象；无需手动 delete
}

void DemoVideoTile::stopAndRelease()
{
    if (!player_) return;
    player_->stop();
    // 解绑输出，有助于 DirectShow 侧释放视频表面 / 句柄
    player_->setVideoOutput(static_cast<QVideoWidget*>(nullptr));
    // 不清空 playlist，让 resumePlay() 能无缝恢复
}

void DemoVideoTile::resumePlay()
{
    if (!player_) return;
    // 重新绑定输出并继续循环
    player_->setVideoOutput(video_);
    player_->play();
}
