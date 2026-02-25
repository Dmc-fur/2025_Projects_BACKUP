#ifndef PLAYBACKWIDGET_H
#define PLAYBACKWIDGET_H

#include <QWidget>
#include <QDate>
#include <QTimer>
#include <QElapsedTimer>

class QLabel;
class QPushButton;
class QTableWidget;
class QSlider;
class QComboBox;
class QDateEdit;
class QHBoxLayout;
class QVBoxLayout;
class PlayThread;

/**
 * @brief PlaybackWidget —— 回放页面主框架（简化版：进度用定时器，导出=复制源文件）
 */
class PlaybackWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PlaybackWidget(QWidget *parent = nullptr);

    void setCurrentUser(const QString &account, const QString &nickname);

signals:
    void requestBackToMain();

public slots:
    void bootstrap();
    void setDefaultPauseOnFinish();

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    // 顶部
    void onTickTime();
    void onLogoutClicked();

    // 查询/分页
    void onQueryDateChanged();
    void onQueryTodayClicked();
    void onSearchClicked();
    void onPrevPage();
    void onNextPage();
    void onListDoubleClicked(int row, int col);

    // 播控
    void onPlayPause();
    void onSpeedChanged(int idx);
    void onPlayModeChanged(int idx);

    // 进度条（仅显示用）
    void onProgressTick();

    // 导出（实际复制文件）
    void onExportClicked();

private:
    // UI
    void buildUI();
    void refreshList();
    void updatePageLabel();
    void defaultPlayFirstIfAny();
    void startPlayByRow(int row);
    QString absPathOfRow(int row) const;

    // 播放线程管理
    void startPlayFile(const QString& absPath);
    void stopPlayThread(bool wait=true);

private slots:
    // 解码线程回调（只用帧图与完结）
    void onFrameReady(const QImage& img);
    void onThreadFinished();

private:
    // ------- 顶部 -------
    QLabel*      logoLab_;
    QLabel*      titleLab_;
    QLabel*      timeLab_;
    QLabel*      userLab_;
    QPushButton* btnLogout_;

    // ------- 右侧列表区 -------
    QDateEdit*     dateEdit_;
    QPushButton*   btnToday_;
    QPushButton*   btnSearch_;
    QTableWidget*  table_;
    QPushButton*   btnPrev_;
    QLabel*        pageLab_;
    QPushButton*   btnNext_;

    // ------- 左侧播放区 -------
    QLabel*     playerView_ = nullptr;
    QSlider*    seekSlider_;    // 仅显示，不可拖动
    QPushButton* btnPlayPause_;
    QComboBox*  speedBox_;
    QComboBox*  modeBox_;
    QPushButton* btnExport_;

    // ------- 状态 -------
    QString   curUserAccount_;
    QString   curUserNickname_;

    QTimer    clockTimer_;        // 顶部时钟
    QTimer    progressTimer_;     // ★ 进度条定时器
    bool      playing_;
    int       curDurationMs_;     // 当前视频时长（毫秒，来自列表列“时长(s)”×1000）
    int       curRow_;            // 当前播放的列表行

    // 分页/筛选
    int       pageIndex_;
    int       pageSize_;
    int       totalRows_;
    int       totalPages_;
    QDate     filterDate_;

    // 播放
    PlayThread*   dec_ = nullptr;
    QElapsedTimer frameLimiter_;
    double        curRate_ = 1.0;
};

#endif // PLAYBACKWIDGET_H
