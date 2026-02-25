#include "welcomewidget.h"
#include "setupwidget.h"
#include "chartwidget.h"
#include "mainscreenwidget.h"
#include "loginwidget.h"
#include "view/playbackwidget.h"

#include <QPainter>
#include <QIcon>
#include <QTimer>
#include <QDebug>
#include <QStackedWidget>
#include <QStyle>
#include <QApplication>
#include <QDesktopWidget>
#include <QMessageBox>
#include <QCoreApplication>
#include <QDir>


// 构造函数：完成视图/场景的初始化、加载角色与背景、启动定时器驱动动画
WelcomeWidget::WelcomeWidget(QWidget* parent) : QGraphicsView(parent)
{
    setWindowIcon(QIcon(":/resources/images/player03.png"));
    setWindowTitle("开机动画");

    // 说明：尺寸是视觉风格的组成，保持为固定大小可以避免布局阶段的闪动；
    // 如需全屏/自适应，可改为 showFullScreen() 或取消 setFixedSize。
    setFixedSize(950, 500);
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);

    // QGraphicsScene 作为“舞台”，QGraphicsView 负责展示（视口）
    myscene = new QGraphicsScene(this);
    setScene(myscene);
    setSceneRect(0, 0, width() - 2, height() - 2);
    updateBackground();

    // 两个角色图元（MyItem 里封装了图像与尺寸限制）
    const QSizeF maxItemSize(300, 300);
    item1 = new MyItem(":/resources/images/player02.png", 0, maxItemSize, this);
    myscene->addItem(item1);
    item1->setPos(300, 400);

    item2 = new MyItem(":/resources/images/player07.png", 0, maxItemSize, this);
    myscene->addItem(item2);
    item2->setPos(750, 300);

    // 定时器：每 ~16ms 触发一次 onTick()，实现“逐帧”位移与碰撞检测
    connect(&timer, &QTimer::timeout, this, &WelcomeWidget::onTick);
    timer.start(16); // ~60 FPS
}

// 尺寸变化：同步更新场景矩形与背景，从而使背景在拉伸时保持填充效果
void WelcomeWidget::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    setSceneRect(0, 0, width() - 2, height() - 2);
    updateBackground();
}

// 背景图：根据当前视图大小拉伸，避免留白；如需保持比例可选 KeepAspectRatio
void WelcomeWidget::updateBackground()
{
    const QPixmap bg = QPixmap(":/resources/images/bg02.jpg")
                           .scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    setBackgroundBrush(QBrush(bg));
}

// 动画逐帧更新：item1 沿 X 轴移动；到右边缘则“贴边”；与 item2 碰撞则进入收尾
void WelcomeWidget::onTick()
{
    if (finished || !item1 || !item2) return;

    // 简单的水平匀速
    item1->moveBy(vx, 0);

    // 到达右边界时，避免越界（将右端对齐到视口右侧）
    const qreal rightEdge = sceneRect().right();
    const qreal over = item1->sceneBoundingRect().right() - rightEdge;
    if (over > 0) item1->setX(item1->x() - over);

    // 碰撞检测：一旦检测到与 item2 相交，停止动画并进入收尾
    if (item1->collidesWithItem(item2)) {
        finished = true;
        timer.stop();
        showFlagAndClose();
    }
}

// 展示“旗帜”图案来强化“碰撞成功”的仪式感，稍停后关闭动画窗口并进入下一阶段
void WelcomeWidget::showFlagAndClose()
{
    // 取两个图元的包围盒并求交集，得到显示旗帜的中心点
    QRectF r1 = item1->sceneBoundingRect();
    QRectF r2 = item2->sceneBoundingRect();
    QRectF inter = r1.intersected(r2);
    QPointF center = inter.isEmpty() ? (r1.center() + r2.center()) * 0.5 : inter.center();

    // 旗帜图标（大小适中即可）
    QPixmap flag(":/resources/images/player03.png");
    if (!flag.isNull()) {
        QPixmap scaled = flag.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        flagItem = new QGraphicsPixmapItem(scaled);
        myscene->addItem(flagItem);
        flagItem->setZValue(999); // 置于最上层
        flagItem->setPos(center - QPointF(scaled.width()/2.0, scaled.height()/2.0));
    }

    // 短暂停留 1s：结尾展示 → 关闭自身 → 进入设置界面
    QTimer::singleShot(1000, this, [this]() {
        emit welcomeFinished();
        this->close();
        openSetup();
    });
}

// 播放结束后打开设置界面；设置完成时创建主界面，并把主界面发出的导航请求接入本类
void WelcomeWidget::openSetup()
{
    auto *setup = new SetUpWidget;
    setup->show();

    // 说明：settingsAccepted 返回录制/串口等工作参数；拿到后 new ChartWidget 并尝试打开
    connect(setup, &SetUpWidget::settingsAccepted, this,
            [this, setup](const RecordingSettings& r){
        auto *ctrl = new ChartWidget;
        if (!ctrl->openWith(r.comName)) {
            ctrl->deleteLater(); // 打开失败：停留在设置页或弹错
            return;
        }

        // 创建主界面并显示
        mainScr = new MainScreenWidget(ctrl);
        connect(mainScr, &MainScreenWidget::requestAppExit, this, [this](){
            if (!mainScr) return;
            if (mainScr->confirmExitAndFinalize()) {
                QCoreApplication::quit();  // 已收尾+入库，直接退出，无二次弹窗
            }
        });

        // === 创建 stacked + 另外两页 ===
        if (!loginDlg_)  loginDlg_  = new LoginWidget;      // 登录页（复用）
        if (!playback_)  playback_  = new PlaybackWidget;   // 回放页
        if (!stacked_)   stacked_   = new QStackedWidget;   // 页面容器

        stacked_->addWidget(mainScr);
        stacked_->addWidget(playback_);

        // 主界面 -> 导航
        connect(mainScr,  &MainScreenWidget::requestOpenLogin,
                this,     &WelcomeWidget::onRequestOpenLogin);
        connect(mainScr,  &MainScreenWidget::requestOpenPlayer,
                this,     &WelcomeWidget::onRequestOpenPlayer);

        // 登录成功：记录用户并跳转（下面有实现）
        connect(loginDlg_, &LoginWidget::loginSuccess,
                this,      &WelcomeWidget::onLoginSuccess);

        // 回放 -> 返回主界面
        connect(playback_, &PlaybackWidget::requestBackToMain,
                this,      &WelcomeWidget::onPlaybackBackToMain);

        // 初始显示主界面
        stacked_->setCurrentWidget(mainScr);
        stacked_->resize(1280, 800);

        // 居中到当前屏
        QRect screen = QApplication::desktop()->availableGeometry(stacked_);
        QRect geo = QStyle::alignedRect(Qt::LeftToRight, Qt::AlignCenter,
                                        stacked_->size(), screen);
        stacked_->setGeometry(geo);

        stacked_->setCurrentWidget(mainScr);
        stacked_->installEventFilter(this);// ★★★ 关键：让 WelcomeWidget 监听 stacked_ 的关闭事件
        stacked_->show();


        // 关闭设置页，释放资源
        setup->close();
        setup->deleteLater();

    });
}


void WelcomeWidget::onRequestOpenLogin()
{
    if (!loginDlg_) {
        // 懒创建：让 LoginWidget 作为独立窗口弹出
        loginDlg_ = new LoginWidget(nullptr);            // 顶层窗口
        loginDlg_->setWindowFlag(Qt::Dialog, true);      // 对话框外观
        loginDlg_->setWindowModality(Qt::ApplicationModal); // 模态（可改为非模态）
        loginDlg_->setAttribute(Qt::WA_DeleteOnClose, true); // 关闭即销毁，防止内存泄漏
        loginDlg_->setWindowTitle(QStringLiteral("登录"));

        // 登录成功回调
        connect(loginDlg_, &LoginWidget::loginSuccess,
                this,      &WelcomeWidget::onLoginSuccess,
                Qt::UniqueConnection);

        // 窗口被关闭（包括点“取消”），把指针置空，避免悬垂指针
        connect(loginDlg_, &QObject::destroyed, this, [this](){
            loginDlg_ = nullptr;
        });
    }

    loginDlg_->show();
    loginDlg_->raise();
    loginDlg_->activateWindow();

    // 让弹窗居中
    if (stacked_) {
        const QRect pr = stacked_->geometry();
        const QSize sz = loginDlg_->size();
        loginDlg_->move(pr.center() - QPoint(sz.width()/2, sz.height()/2));
    }
}



void WelcomeWidget::onRequestOpenPlayer()
{
    if (!stacked_ || !playback_) return;

    // 若已登录则直接进回放，否则先去登录
    if (!curAccount_.isEmpty()) {
        // ★ 进入回放前：先让主界面节流资源
        if (mainScr) mainScr->suspendForPlayback();

        playback_->setCurrentUser(curAccount_, curNickname_);
        playback_->setDefaultPauseOnFinish();   // ★ 默认“播完暂停”
        playback_->bootstrap();                 // 刷列表（可保留自动开播或自行关闭）
        stacked_->setCurrentWidget(playback_);
    } else {
        stacked_->setCurrentWidget(loginDlg_);
    }
}

void WelcomeWidget::onLoginSuccess(int userId, const QString &account, const QString &nickname)
{
    curUserId_  = userId;
    curAccount_ = account;
    curNickname_= nickname;

    if (loginDlg_) loginDlg_->close();

    // 直接进入回放
    if (playback_) {
        // ★ 进入回放前：先让主界面节流资源
        if (mainScr) mainScr->suspendForPlayback();

        playback_->setCurrentUser(curAccount_, curNickname_);
        playback_->setDefaultPauseOnFinish();   // ★ 默认“播完暂停”
        playback_->bootstrap();
        if (stacked_) stacked_->setCurrentWidget(playback_);
    }
}

// 回放页点击“返回主界面”
void WelcomeWidget::onPlaybackBackToMain()
{
    if (stacked_ && mainScr) {
        stacked_->setCurrentWidget(mainScr);
        // ★ 回到主界面：恢复 Demo 与预览
        mainScr->resumeAfterPlayback();
    }
}




void WelcomeWidget::closeEvent(QCloseEvent* e)
{
    // 若当前页是主界面，则把“是否退出 + 收尾入库”委托给主界面统一处理
    if (mainScr && stacked_ && stacked_->currentWidget() == mainScr) {
        if (mainScr->confirmExitAndFinalize()) {
            e->accept();   // 确认 → 关闭顶层 → 真正退出
        } else {
            e->ignore();   // 取消 → 不退出
        }
        return;
    }

    // 其他页面（欢迎/设置/回放等）可直接关闭顶层
    QGraphicsView::closeEvent(e);
}

bool WelcomeWidget::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == stacked_ && ev->type() == QEvent::Close) {
        // 只有当前页是“主界面”时才弹确认；其它页按默认行为关闭
        if (mainScr && stacked_->currentWidget() == mainScr) {
            // 弹窗挂在主界面上，视觉上就出现在主界面
            const bool ok = mainScr->confirmExitAndFinalize();
            auto *ce = static_cast<QCloseEvent*>(ev);
            if (!ok) {
                ce->ignore();      // 用户取消 → 拦截这次关闭
                return true;       // 事件已处理，停止向下分发
            }
            // 用户确认：允许 stacked_ 正常关闭（应用随之退出）
            ce->accept();
            return false;          // 继续让对象处理（会关闭窗口）
        }
    }
    return QGraphicsView::eventFilter(obj, ev);
}
