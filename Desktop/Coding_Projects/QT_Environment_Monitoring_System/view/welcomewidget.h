#ifndef WELCOMEWIDGET_H
#define WELCOMEWIDGET_H

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QTimer>
#include <QResizeEvent>
#include <QCloseEvent>
#include "tools/myitem.h"

// 说明：WelcomeWidget 作为程序启动后的第一个可视窗口，职责包括：
// 1) 播放开机动画（QGraphicsView + QGraphicsScene）；
// 2) 动画结束后，打开设置界面；
// 3) 设置完成后，创建并展示主界面（MainScreenWidget）；
// 4) 统一处理主界面发起的页面导航请求（打开登录、打开播放器等）；
// 5) 记录当前在线用户信息（登录成功后），并把登录状态同步给主界面。

// 前置声明，避免头文件过重
class SetUpWidget;
class MainScreenWidget;
class LoginWidget;
class QStackedWidget;
class PlaybackWidget;

class WelcomeWidget : public QGraphicsView
{
    Q_OBJECT
public:
    explicit WelcomeWidget(QWidget* parent = nullptr);

signals:
    // 播放结束时抛出的信号，外部如需监听可使用（内部也会直接继续流程）
    void welcomeFinished();

private slots:
    // 动画驱动的“逐帧”回调（由 QTimer 约 ~60 FPS 触发）
    void onTick();

    // ===== 页面导航相关槽 =====
    void onRequestOpenLogin();                                  // 主界面 -> 登录
    void onRequestOpenPlayer();                                 // 主界面 -> 回放
    void onLoginSuccess(int uid, const QString& account, const QString& nickname);
    void onPlaybackBackToMain();                                // 回放 -> 主界面

private:
    // 用当前窗口大小刷新场景背景（拉伸自适应）
    void updateBackground();
    // 当两个角色碰撞后，展示旗帜图，并在短暂停留后收尾和进入下一步
    void showFlagAndClose();

    // 播放结束后直接打开设置界面（在设置完成后创建主界面）
    void openSetup();

private:
    // ===== 开机动画相关 =====
    QGraphicsScene*        myscene { nullptr };
    MyItem*                item1   { nullptr };
    MyItem*                item2   { nullptr };
    QGraphicsPixmapItem*   flagItem{ nullptr };
    QTimer                 timer;          // 驱动动画的定时器（约 16ms 回调一次）
    qreal                  vx = 3.0;       // item1 的水平速度
    bool                   finished = false;

    // ===== 应用级对象与状态 =====
    MainScreenWidget*      mainScr { nullptr };   // 主界面指针（设置完成后创建）
    LoginWidget*           loginDlg_{ nullptr };   // 登录界面（按需创建、复用）
    QStackedWidget* stacked_  { nullptr };
    PlaybackWidget* playback_ { nullptr };

    // 当前在线用户信息（登录成功后写入）
    int                    curUserId_     = -1;
    QString                curAccount_;
    QString                curNickname_;


protected:
    void resizeEvent(QResizeEvent *event) override;// 显示区域尺寸变化时，需要更新场景矩形与背景以适配窗口
    void closeEvent(QCloseEvent* e) override;
    bool eventFilter(QObject* obj, QEvent* ev) override;
};

#endif // WELCOMEWIDGET_H
