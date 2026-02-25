#ifndef MAINSCREENWIDGET_H
#define MAINSCREENWIDGET_H

#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QTableWidget>
#include <QHeaderView>
#include "livecameratile.h"
#include "chartwidget.h"  // 串口+曲线+控制

class VideoViewport;

/**
 * @brief MainScreenWidget
 * 机房环境监测系统的“大屏主界面”主体 Widget
 *
 * 结构分三列（与需求/草图一致）：
 * 1) 左侧：从上到下依次为
 *    - EnvNowWidget（当前温湿度/光照等即时信息）
 *    - TempHumiLineWidget（30s 温湿度曲线，占位，后续替换为 QtCharts 折线）
 *    - WeekTempBarWidget（每日最高/最低温柱状统计，占位，后续替换为 QtCharts 柱状）
 *
 * 2) 中间：从上到下依次为
 *    - TitleBarWidget（标题栏：系统名/时间/Logo 等按需扩展）
 *    - VideoWallWidget（四分屏视频：1 路摄像头 + 3 路本地视频模拟；先占位，后续替换为真实播放器）
 *    - ViewModeWidget（显示方式切换按钮：单屏/四分屏；仅占位，槽函数后续实现）
 *
 * 3) 右侧：从上到下依次为
 *    - DeviceListWidget（设备列表：id/名称/接入时间；先用表格/列表占位）
 *    - AlarmListWidget（告警信息：滚动/分页展示最近 N 条；先占位）
 *    - AlarmPieWidget（告警统计信息：按类型/等级占比的饼图；先占位）
 *
 * - 每个小部件独立为一个 QWidget，便于后续单独开发与联动。
 */


class MainScreenWidget : public QWidget
{
    Q_OBJECT
public:
//    explicit MainScreenWidget(QWidget *parent = nullptr);
    explicit MainScreenWidget(ChartWidget* ctrl, QWidget *parent = nullptr);

    // ==========  登录状态接口 ==========
    void setLoggedIn(bool v) { loggedIn_ = v; }

signals:
    // ==========  界面跳转信号 ==========
    void requestOpenLogin();   // 未登录 → 打开登录界面
    void requestOpenPlayer();  // 已登录 → 打开视频播放界面

private slots:
    // ========== 预留的交互槽函数（后续实现） ==========
    void onSwitchToSingle();   // 切换为“单屏显示”（中间四分屏 -> 仅显示主通道）
    void onSwitchToQuad();     // 切换为“四分屏显示”
    void onTickUpdate();       // 定时刷新（时钟/折线新点/统计聚合等）
    void refreshAlarmPage();   // 从 DB 拉取当前页 5 条
    void advanceAlarmPage();   // 翻到下一页

    void onPlaybackClicked();
    void onLoginSuccess(int userId, const QString &account, const QString &nickname);

private:
    /**
     * @brief initUI
     * @param ctrl :从外部接受进图表之类的界面
     * 构建主界面的所有控件与布局（左/中/右三列），并在每个位置放入占位小部件。
     * 这些占位小部件只是一层“壳”（标题 + 提示文字），后续可被真实组件替换。
     */

    void initUI(ChartWidget* ctrl);
    /**
     * @brief initQss
     * 加载主界面的样式
     */
    void initQss();


    /**
     * @brief makeCard
     * 工具函数：创建一个“占位卡片”（标题 + 中心提示），用于先把格子撑起来。
     * 后续调用 setBodyToCard() 可把占位内容替换成真实子控件（图表/列表/视频窗口）。
     * @param title：卡片标题文字
     * @param hint：卡片中部的提示/占位文字（比如 “TODO 折线图”）。
     * @param parent：这张卡片的父控件（决定显示位置/生命周期）。父控件销毁 → 自动销毁所有子对象，这样就不用手动delete子控件
     */
    QWidget* makeCard(const QString &title, const QString &hint, QWidget *parent = nullptr) const;
    // 重载，直接内部创建好带内容的card
    QWidget* makeCard(const QString &title, QWidget *body, QWidget *parent) const;

    /**
     * @brief setBodyToCard
     * 将一个真实的 QWidget（图表/列表/播放器）塞进占位卡片中，替换提示文本。
     * @param card  由 makeCard() 创建的容器
     * @param body  真实内容控件（所有权交给 card）
     */
    void setBodyToCard(QWidget *card, QWidget *body) const;

private:
    // =========================
    //  整体三列布局
    // =========================
    QHBoxLayout *rootLayout = nullptr;  // 主体横向布局：左列 | 中列 | 右列

    QWidget     *leftCol    = nullptr;  // 左列容器：EnvNow / Line / Bar
    QVBoxLayout *leftLay    = nullptr;

    QWidget     *centerCol  = nullptr;  // 中列容器：Title / VideoWall / Switch
    QVBoxLayout *centerLay  = nullptr;

    QWidget     *rightCol   = nullptr;  // 右列容器：Device / Alarm / Pie
    QVBoxLayout *rightLay   = nullptr;

    // =========================
    //  左列部件
    // =========================
    QWidget *envNowCard   = nullptr;    // 当前环境占位卡片（温/湿/光）
    QWidget *lineChartCard= nullptr;    // 30s 温湿度曲线占位卡片
    QWidget *barChartCard = nullptr;    // 每日最高/最低温占位卡片
    QWidget* makeWeekHiLoBar(QWidget* parent = nullptr);    //建立最高最低温图表格

    // =========================
    //  中列部件
    // =========================
    QWidget     *titleCard    = nullptr;// 标题卡片
    QWidget     *videoWallBox = nullptr;// 四分屏容器（内部用 QGridLayout 放 2x2 占位卡片）
    QGridLayout *videoGrid    = nullptr;
    QWidget     *videoCard00  = nullptr;// 通道1
    QWidget     *videoCard01  = nullptr;// 通道2
    QWidget     *videoCard10  = nullptr;// 通道3
    QWidget     *videoCard11  = nullptr;// 通道4
    QWidget     *switchCard   = nullptr;// 切换按钮卡片（单屏/四屏）

    QPushButton *btnSingle    = nullptr;// “单屏显示”按钮（挂到 switchCard）
    QPushButton *btnQuad      = nullptr;// “四分屏显示”按钮（挂到 switchCard）

    enum class ViewMode { Quad, Single };
    ViewMode viewMode_ = ViewMode::Quad;
    void applyQuadLayout();    // 恢复 2x2
    void applySingleLayout();  // 通道1 独占 2x2

    VideoViewport* vp00_ = nullptr;
    VideoViewport* vp01_ = nullptr;
    VideoViewport* vp10_ = nullptr;
    VideoViewport* vp11_ = nullptr;

    // =========================
    //  右列部件
    // =========================
    QWidget *deviceListCard = nullptr;  // 设备列表卡片
    QWidget *alarmListCard  = nullptr;  // 告警信息卡片（滚动/分页展示）
    QWidget *alarmPieCard   = nullptr;  // 告警统计饼图卡片
    QTableWidget *alarmTable_{nullptr};
    QWidget* makeDeviceTable(QWidget* parent = nullptr);
    QTimer pageTimer_;           // 5s 翻页
    int pageSize_ = 5;
    int curPage_  = 0;
    int totalPages_ = 1;

    // =========================
    //  定时器（还没做）
    // =========================
    QTimer  tickTimer;                  // 全局心跳

    QPushButton *btnP2_ = nullptr;      // 悬浮按钮（回放），点击触发跳转
    bool         loggedIn_ = false;     // 登录状态标记

protected:
    void paintEvent(QPaintEvent *event) override;
    void closeEvent(QCloseEvent* e) override;
    bool eventFilter(QObject* obj, QEvent* ev) override;

signals:
    void requestAppExit();   // 主界面请求整个应用退出（给 WelcomeWidget 统一处理）

public:
    // 在主界面上弹确认框；选择“是”则收尾写库，并返回 true；否则返回 false
    bool confirmExitAndFinalize();

    // ★ 供外部（WelcomeWidget）在“进入/退出 回放页”时调用
    void suspendForPlayback();     // 暂停 Demo + 暂停实时预览（保留录制）
    void resumeAfterPlayback();    // 恢复 Demo + 恢复实时预览

};
#endif // MAINSCREENWIDGET_H
