#ifndef DEMOVIDEOTILE_H
#define DEMOVIDEOTILE_H

#include <QWidget>
class QMediaPlayer;
class QVideoWidget;
class QMediaPlaylist;

class DemoVideoTile : public QWidget {
    Q_OBJECT
public:
    explicit DemoVideoTile(const QString& file, QWidget* parent = nullptr);
    ~DemoVideoTile() override;

    // 进入回放时调用：停止播放并尽量释放底层表面/句柄
    void stopAndRelease();

    // 返回主界面时调用：恢复播放（仍为静音循环）
    void resumePlay();

private:
    QMediaPlayer*   player_   = nullptr;
    QVideoWidget*   video_    = nullptr;
    QMediaPlaylist* playlist_ = nullptr;
};
#endif // DEMOVIDEOTILE_H
