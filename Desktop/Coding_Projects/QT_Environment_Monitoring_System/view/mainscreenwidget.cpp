#include "mainscreenwidget.h"
#include "data/QtSQLop.h"
#include "alarmpiewidget.h"
#include "demovideotile.h"
#include "tools/videoviewport.h"
#include "livecameratile.h"

// Qt 基础组件
#include <QFile>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QScrollBar>
#include <QPainter>
#include <QMessageBox>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>

// Qt Charts
#include <QtCharts/QBarSet>
#include <QtCharts/QStackedBarSeries>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QScatterSeries>
#include <QtCharts/QChartView>




// ---------------- 工具：创建占位“卡片”。 ----------------
QWidget* MainScreenWidget::makeCard(const QString &title, const QString &hint, QWidget *parent) const
{
    QWidget *card = new QWidget(parent);
    card->setObjectName("Card");

    QVBoxLayout *lay = new QVBoxLayout(card);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->setSpacing(6);

    QLabel *labTitle = new QLabel(title, card);
    labTitle->setObjectName("CardTitle");

    QLabel *labHint  = new QLabel(hint, card);
    labHint->setObjectName("CardHint");
    labHint->setAlignment(Qt::AlignCenter);

    lay->addWidget(labTitle);
    lay->addWidget(labHint, 1);
    return card;
}

//  重载一个版本来实现一步到位，内部新建一个没提示的card然后直接赋值过去
QWidget* MainScreenWidget::makeCard(const QString& title, QWidget* body, QWidget* parent) const
{
    QWidget* card = makeCard(title, QString(), parent);
    setBodyToCard(card, body);
    return card;
}



// 用真实控件替换卡片中的提示文本
void MainScreenWidget::setBodyToCard(QWidget *card, QWidget *body) const
{
    if (!card || !body) return;
    auto *lay = qobject_cast<QVBoxLayout*>(card->layout());
    if (!lay) return;

    if (auto *hint = card->findChild<QLabel*>("CardHint")) {
        lay->removeWidget(hint);
        hint->deleteLater();
    }
    lay->addWidget(body, 1);
}

// ---------------- 构造/初始化 ----------------
MainScreenWidget::MainScreenWidget(ChartWidget* ctrl, QWidget *parent)
    : QWidget(parent)
{
    initUI(ctrl);
    initQss();
    connect(&tickTimer, &QTimer::timeout, this, &MainScreenWidget::onTickUpdate);
    tickTimer.start(1000);

    // 告警即时显示
    connect(&pageTimer_, &QTimer::timeout, this, &MainScreenWidget::advanceAlarmPage);
    pageTimer_.start(5000); // 每 5s 翻页

    // 触发则从 DB 刷新当前页
    auto am = ctrl->findChild<AlarmManager*>();
    if (am) {
        connect(am, &AlarmManager::alarmRaised, this,
                [this](QtSQLop::AlarmType, QtSQLop::AlarmLevel, const QString&){
                    // 告警产生：重算总页数并刷新当前页
                    int total = QtSQLop::countAlarms();
                    totalPages_ = qMax(1, (total + pageSize_ - 1) / pageSize_);
                    // 保持当前页不变，只刷新
                    refreshAlarmPage();

                    // 饼图：当前已通过 tickTimer 每秒刷新；也可在告警时手动刷新
                    if (auto pie = alarmPieCard->findChild<AlarmPieWidget*>())
                        pie->refresh();
                });
    }
}


void MainScreenWidget::paintEvent(QPaintEvent *e)
{
    QWidget::paintEvent(e);
    static QPixmap bg(":/resources/images/智能监控可视化界面.jpg");   // 资源图，只加载一次
    QPainter p(this);

    // 等比例铺满并裁剪
    QPixmap scaled = bg.scaled(size(),
                               Qt::KeepAspectRatioByExpanding,
                               Qt::SmoothTransformation);
    const QPoint topLeft((width() - scaled.width()) / 2,
                         (height() - scaled.height()) / 2);
    p.drawPixmap(topLeft, scaled);
}


void MainScreenWidget::initUI(ChartWidget* ctrl)    // 传入后台控制器
{
    this->setWindowTitle(QStringLiteral("智能机房环境监测系统 - 大屏主界面"));
    this->setWindowIcon(QIcon(":/resources/images/player03.png"));
    this->resize(1920, 1080);
    // 锁定到当前大小，禁用最大化
    this->setFixedSize(this->size());
    this->setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);

    // 主体三列
    rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    // ====================【】 左列：当前环境 / 折线 / 柱状 【】==================== //
    leftCol = new QWidget(this);
    leftLay = new QVBoxLayout(leftCol);
    leftLay->setContentsMargins(0,0,0,0);
    leftLay->setSpacing(8);     // 元素间距 8px

    // 顶部 - 环境数值条
    envNowCard = makeCard(QStringLiteral(""),ctrl->makeEnvStrip(leftCol),leftCol);

    // 中部 - 折线图
    // 取出图表视图
    QtCharts::QChartView *view = ctrl->takeChartView();

    // 固定图表本身的大小
    view->setFixedSize(400, 250);
    view->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    // 进一步让图表更紧凑一些
    if (view->chart()) {
        view->chart()->setMargins(QMargins(6,6,6,6));
        if (view->chart()->legend()) view->chart()->legend()->setVisible(false);
    }

    // 用一个包裹容器来“居中 + 抵抗拉伸”
    QWidget *chartWrap = new QWidget(leftCol);
    QVBoxLayout *wrapLay = new QVBoxLayout(chartWrap);
    wrapLay->setContentsMargins(0,0,0,0);
    wrapLay->setSpacing(0);
    // 上下各放一个弹簧，让固定尺寸的view始终居中
    wrapLay->addStretch();
    wrapLay->addWidget(view, 0, Qt::AlignHCenter | Qt::AlignVCenter);
    wrapLay->addStretch();

    // 作为卡片内容放进去
    lineChartCard = makeCard(QStringLiteral(""), chartWrap, leftCol);

    barChartCard = makeCard(QStringLiteral(""), makeWeekHiLoBar(nullptr), leftCol);

    // 可以调比例，目前用 1:1:1：
    leftLay->addWidget(envNowCard,    /*stretch*/1);
    leftLay->addWidget(lineChartCard, /*stretch*/1);
    leftLay->addWidget(barChartCard,  /*stretch*/1);



    // ====================【】 中列：标题 / 四分屏 / 切换 【】==================== //
    centerCol = new QWidget(this);
    centerLay = new QVBoxLayout(centerCol);
    centerLay->setContentsMargins(0,0,0,0);
    centerLay->setSpacing(8);

    titleCard = makeCard(QStringLiteral(""), QStringLiteral(""), centerCol);

    // 四分屏容器
    videoWallBox = new QWidget(centerCol);
    videoGrid = new QGridLayout(videoWallBox);
    videoGrid->setContentsMargins(0,0,0,0);
    videoGrid->setSpacing(8);

    videoCard00 = makeCard(QStringLiteral(""), QStringLiteral("实际摄像头"), videoWallBox);
    videoCard01 = makeCard(QStringLiteral(""), QStringLiteral("视频"), videoWallBox);
    videoCard10 = makeCard(QStringLiteral(""), QStringLiteral("视频"), videoWallBox);
    videoCard11 = makeCard(QStringLiteral(""), QStringLiteral("视频"), videoWallBox);

    videoGrid->addWidget(videoCard00, 0, 0, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    videoGrid->addWidget(videoCard01, 0, 1, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    videoGrid->addWidget(videoCard10, 1, 0, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    videoGrid->addWidget(videoCard11, 1, 1, 1, 1, Qt::AlignLeft | Qt::AlignTop);


    // —— 通道1：实时监控 —— （原来直接 setBodyToCard(videoCard00, live);）
    // —— 通道2/3/4：演示视频 ——  :contentReference[oaicite:8]{index=8}
    {
        int sizeW_per_vp = 440, sizeH_per_vp = 320;
        auto *live = new LiveCameraTile(videoWallBox);                    // 实时预览体  :contentReference[oaicite:7]{index=7}
        vp00_ = new VideoViewport(live, videoWallBox);

        // 四分屏：方框 QSize(sizeW_per_vp, sizeH_per_vp) ，放在卡片内距 QMargins(左,上,右，下)
        vp00_->setQuadBox(QSize(sizeW_per_vp, sizeH_per_vp), QMargins(0, 0, 0, 0));
        // 单屏
        vp00_->setSingleBox(QSize(880, 680), QMargins(0, 0, 0, 0)); //尺寸改小一点，不然显示容易爆炸
        setBodyToCard(videoCard00, vp00_);


        const QString base = QCoreApplication::applicationDirPath();
        auto *demo2 = new DemoVideoTile(QDir(base).filePath("demo_videos/demo02.wmv"), videoWallBox);
        auto *demo3 = new DemoVideoTile(QDir(base).filePath("demo_videos/demo03.wmv"), videoWallBox);
        auto *demo4 = new DemoVideoTile(QDir(base).filePath("demo_videos/demo04.wmv"), videoWallBox);

        vp01_ = new VideoViewport(demo2, videoWallBox);
        vp10_ = new VideoViewport(demo3, videoWallBox);
        vp11_ = new VideoViewport(demo4, videoWallBox);

        vp01_->setQuadBox( QSize(sizeW_per_vp, sizeH_per_vp), QMargins(0, 0, 0, 0) );
        vp10_->setQuadBox( QSize(sizeW_per_vp, sizeH_per_vp), QMargins(0, 0, 0, 0) );
        vp11_->setQuadBox( QSize(sizeW_per_vp, sizeH_per_vp), QMargins(0, 0, 0, 0) );

        vp01_->setSingleBox( QSize(0, 0), QMargins(0, 0, 0, 0) );
        vp10_->setSingleBox( QSize(0, 0), QMargins(0, 0, 0, 0) );
        vp11_->setSingleBox( QSize(0, 0), QMargins(0, 0, 0, 0) );

        setBodyToCard(videoCard01, vp01_);
        setBodyToCard(videoCard10, vp10_);
        setBodyToCard(videoCard11, vp11_);
        applyQuadLayout();
        viewMode_ = ViewMode::Quad;
    }

    // 切换按钮卡片，下方括号中是在给“显示方式”这张卡片做内容
    switchCard = makeCard(QStringLiteral(""), QStringLiteral(""), centerCol);
    {
        QWidget *switchBody = new QWidget(switchCard);
        QHBoxLayout *h = new QHBoxLayout(switchBody);
        h->setContentsMargins(0,0,0,0);
        h->addStretch();
        btnSingle = new QPushButton(QStringLiteral("单屏显示"), switchBody);
        btnQuad   = new QPushButton(QStringLiteral("四分屏显示"), switchBody);
        btnSingle->setMinimumSize(140, 44);
        btnQuad->setMinimumSize(140, 44);
        h->addWidget(btnSingle);
        h->addSpacing(12);
        h->addWidget(btnQuad);
        h->addStretch();    //左右各放一个可伸缩的间隔

        setBodyToCard(switchCard, switchBody);
        connect(btnSingle, &QPushButton::clicked, this, &MainScreenWidget::onSwitchToSingle);
        connect(btnQuad,   &QPushButton::clicked, this, &MainScreenWidget::onSwitchToQuad);
    }

    centerLay->addWidget(titleCard,   /*stretch*/1);
    centerLay->addWidget(videoWallBox,/*stretch*/6);
    centerLay->addWidget(switchCard,  /*stretch*/1);



    // ====================【】 右列：设备 / 告警 / 饼图  【】==================== //
    rightCol = new QWidget(this);
    rightLay = new QVBoxLayout(rightCol);
    rightLay->setContentsMargins(24,0,0,0);  //rightCol 里的内容整体往右缩进
    rightLay->setSpacing(8);

    deviceListCard = makeCard(QStringLiteral(""), makeDeviceTable(nullptr), rightCol);  //设备列表
    alarmListCard  = makeCard(QStringLiteral(""), QStringLiteral("TODO 滚动/分页"), rightCol);
    alarmPieCard   = makeCard(QStringLiteral(""), QStringLiteral("TODO 饼图"), rightCol);

    // 设置固定宽高
    deviceListCard->setFixedWidth(430);
    deviceListCard->setFixedHeight(315);

    alarmTable_ = new QTableWidget(alarmListCard);
    alarmTable_->setColumnCount(3);
    alarmTable_->setRowCount(pageSize_);           // 每页固定5行
    QStringList headers; headers << "类型" << "等级" << "时间";
    alarmTable_->setHorizontalHeaderLabels(headers);

    // 表格外观：大字号、行高、可见网格
    QFont f = alarmTable_->font();
    f.setPointSize(qMax(12, f.pointSize()+2));     // 比系统字号大两号
    alarmTable_->setFont(f);
    for (int r = 0; r < pageSize_; ++r) alarmTable_->setRowHeight(r, 36);

    alarmTable_->setShowGrid(true);
    alarmTable_->setAlternatingRowColors(true);
    alarmTable_->setSelectionMode(QAbstractItemView::NoSelection);
    alarmTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    alarmTable_->setFocusPolicy(Qt::NoFocus);

    // 列宽策略：时间列更宽，类型/等级自适应
    auto *hh = alarmTable_->horizontalHeader();
    hh->setStretchLastSection(true);
    hh->setSectionResizeMode(0, QHeaderView::ResizeToContents); // 类型
    hh->setSectionResizeMode(1, QHeaderView::ResizeToContents); // 等级
    hh->setSectionResizeMode(2, QHeaderView::Stretch);          // 时间

    // 表格边距尽量贴合卡片
    alarmTable_->setContentsMargins(0,0,0,0);
    alarmTable_->setStyleSheet(
        "QTableWidget { gridline-color: rgba(255,255,255,60); }"
        "QHeaderView::section { padding:6px 8px; }"
    );

    // -------------- 表格控件初始化 ---------------
    // 先用一个初始行高，避免为 0
    for (int r = 0; r < pageSize_; ++r) alarmTable_->setRowHeight(r, 36);

    // 计算“能留给内容行的像素高度”
    int H = 250; // 目标总高
    int headerH = alarmTable_->horizontalHeader()->sizeHint().height();
    int frame = alarmTable_->frameWidth() * 2;  // 上下边框
    int scrollH = alarmTable_->horizontalScrollBar()->isVisible() ?
                  alarmTable_->horizontalScrollBar()->sizeHint().height() : 0;

    // 平均到每一行
    int avail = H - headerH - frame - scrollH;
    int rowH  = qMax(32, avail / pageSize_);  // 给个下限，避免太小

    for (int r = 0; r < pageSize_; ++r) alarmTable_->setRowHeight(r, rowH);

    // 最后把高度定死，确保没有空白
    alarmTable_->setFixedHeight(H);
    alarmTable_->setFixedWidth(410);


    // 放入卡片
    setBodyToCard(alarmListCard, alarmTable_);

    // 分页定时器（ 5s 翻页）
    connect(&pageTimer_, &QTimer::timeout, this, &MainScreenWidget::advanceAlarmPage);
    pageTimer_.start(5000);

    // 初始化第一页
    int total = QtSQLop::countAlarms();
    totalPages_ = qMax(1, (total + pageSize_ - 1) / pageSize_);
    curPage_ = 0;
    refreshAlarmPage();


    // 饼图
    auto *pie = new AlarmPieWidget(alarmPieCard);
    setBodyToCard(alarmPieCard, pie);
    connect(&tickTimer, &QTimer::timeout, pie, &AlarmPieWidget::refresh);   //定时每 10s 刷新
//    connect(am, &AlarmManager::alarmRaised, pie, &AlarmPieWidget::refresh);   //在 alarmRaised 信号来时刷新


    rightLay->addSpacing(60);                // 上部加空白
    rightLay->addWidget(deviceListCard, /*stretch*/1);
    rightLay->addWidget(alarmListCard,  /*stretch*/1);
    rightLay->addWidget(alarmPieCard,   /*stretch*/1);

    // 三列加入主布局（比例 3 : 6 : 3）
    //rootLayout->addWidget(leftCol,   3);
    //单独调整left的各种间距
    QVBoxLayout *leftWrapper = new QVBoxLayout;
    leftWrapper->setContentsMargins(0, 47, 0, 0); // 整个左列下移 20px
    leftWrapper->addWidget(leftCol);
    QWidget *leftWrapWidget = new QWidget(this);
    leftWrapWidget->setLayout(leftWrapper);
    rootLayout->addWidget(leftWrapWidget, 3);


    rootLayout->addWidget(centerCol, 6);
    rootLayout->addWidget(rightCol,  3);

    // ================== 回放按钮 ==================
    // 使用一个透明背景的 QPushButton，只放一个图标。点击它触发跳转判断。
    btnP2_ = new QPushButton(this);
    btnP2_->setObjectName("BtnNavigateP2");
    btnP2_->setFlat(true);
    btnP2_->setCursor(Qt::PointingHandCursor);
    btnP2_->setStyleSheet("QPushButton{background:transparent;border:none;}");

    QIcon ic(":/resources/images/回放.png");
    const QSize iconSz(111, 104);
    btnP2_->move(1280, 923);
    btnP2_->setIcon(ic);
    btnP2_->setIconSize(iconSz);
    btnP2_->setFixedSize(iconSz);

    connect(btnP2_, &QPushButton::clicked, this, &MainScreenWidget::onPlaybackClicked);
}

// === 点击回放按钮后，根据登录状态发出不同信号，让外部去做页面切换 ===
void MainScreenWidget::onPlaybackClicked()
{
    if (loggedIn_) {
        emit requestOpenPlayer();   // 已登录 → 打开“视频播放界面”（外部去响应）
    } else {
        emit requestOpenLogin();    // 未登录 → 打开“登录界面”（外部去响应）
    }
}

// 加载样式（使用 resources/index.qss）
void MainScreenWidget::initQss()
{
    QFile qss(":/resources/index.qss");
    if (qss.open(QFile::ReadOnly)) {
        this->setStyleSheet(qss.readAll());
        qss.close();
    } else {
        // 给卡片/标题一些简单样式，防止全白
        this->setStyleSheet(
            "#Card{background:#133762;border-radius:6px;}"
            "#CardTitle{color:#cfe7ff;font-weight:bold;}"
            "#CardHint{color:#a9c4e8;}"
        );
        qWarning() << "[MainScreen] index.qss not found, using fallback styles.";
    }
}

// ---------------- 槽函数：切换单/四屏 ----------------
//void MainScreenWidget::onSwitchToSingle()
//{
//    // 简单做法：仅显示通道1，隐藏其余三个
//    videoCard00->setVisible(true);
//    videoCard01->setVisible(false);
//    videoCard10->setVisible(false);
//    videoCard11->setVisible(false);
//}

//void MainScreenWidget::onSwitchToQuad()
//{
//    // 显示 2x2 四分屏
//    videoCard00->setVisible(true);
//    videoCard01->setVisible(true);
//    videoCard10->setVisible(true);
//    videoCard11->setVisible(true);
//}
void MainScreenWidget::onSwitchToSingle()
{
    if (viewMode_ == ViewMode::Single) return;
    applySingleLayout();
    viewMode_ = ViewMode::Single;
}

void MainScreenWidget::onSwitchToQuad()
{
    if (viewMode_ == ViewMode::Quad) return;
    applyQuadLayout();
    viewMode_ = ViewMode::Quad;
}


void MainScreenWidget::onTickUpdate()
{
    // 预留：时钟、轻量刷新、动画等
    // qDebug() << "[tick] heartbeat";
}


QT_CHARTS_USE_NAMESPACE

QWidget* MainScreenWidget::makeWeekHiLoBar(QWidget* parent)
{
    // 1) 取数：近7日最高/最低温
    QVector<DayHiLo> rows;
    if (!QtSQLop::open() || !QtSQLop::queryLast7DaysHiLo(rows, /*deviceId=*/1)) {
        auto* w = new QLabel(QStringLiteral("查询失败：%1").arg(QtSQLop::lastError()), parent);
        w->setAlignment(Qt::AlignCenter);
        return w;
    }

    // 2) 组装 X 轴分类、两段数据
    QStringList cats; cats.reserve(rows.size());
    auto *setLow  = new QBarSet(QStringLiteral("最低温"));        // 蓝色
    auto *setHigh = new QBarSet(QStringLiteral("最高温")); // 红色
    setLow->setColor(QColor(0, 122, 255));   // 蓝
    setHigh->setColor(QColor(255, 59, 48));  // 红

    QVector<QPointF> ptsLow, ptsHigh; // 用于文字标签（散点+标签，不画点）
    ptsLow.reserve(rows.size());
    ptsHigh.reserve(rows.size());

    double minY = std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();

    for (int i = 0; i < rows.size(); ++i)
    {
        const auto &r = rows[i];
        const QString cat = r.day.toString("MMdd");
        cats << cat;

        const bool hasLow  = !qIsNaN(r.tmin);
        const bool hasHigh = !qIsNaN(r.tmax);

        double low  = hasLow  ? r.tmin : 0.0;
        double high = (hasHigh && hasLow) ? (r.tmax - r.tmin) : 0.0;

        *setLow  << low;
        *setHigh << high;

        // 准备两个“隐形散点”，只用来显示 tmin / tmax 的文字
        ptsLow  << QPointF(i, hasLow  ? r.tmin : 0.0);
        ptsHigh << QPointF(i, hasHigh ? r.tmax : 0.0);

        if (hasLow)  { minY = qMin(minY, r.tmin); maxY = qMax(maxY, r.tmin); }
        if (hasHigh) { minY = qMin(minY, r.tmax); maxY = qMax(maxY, r.tmax); }
    }

    // 3) 堆叠柱
    auto *series = new QStackedBarSeries;
    series->append(setLow);
    series->append(setHigh);
    series->setLabelsVisible(false); // 我们不用段值作为标签，改用散点标签显示 tmin/tmax

    // 4) 两条“隐形散点”，只显示文字标签（@yPoint 一位小数），颜色分别对应蓝/红
    auto *labLow  = new QScatterSeries; labLow->setMarkerSize(0.1);
    auto *labHigh = new QScatterSeries; labHigh->setMarkerSize(0.1);
    labLow->setColor(Qt::transparent);  labLow->setBorderColor(Qt::transparent);
    labHigh->setColor(Qt::transparent); labHigh->setBorderColor(Qt::transparent);
    labLow->setPointLabelsVisible(true);  labHigh->setPointLabelsVisible(true);
    labLow->setPointLabelsFormat("@yPoint");  labHigh->setPointLabelsFormat("@yPoint");
    labLow->setPointLabelsClipping(false);    labHigh->setPointLabelsClipping(false);
    labLow->setPointLabelsColor(QColor(0,122,255));
    labHigh->setPointLabelsColor(QColor(255,59,48));
    // 设置 1 位小数
    labLow->setPointLabelsFormat(QStringLiteral("%1").arg("%L1").replace("%L1","@yPoint"));
    labHigh->setPointLabelsFormat(QStringLiteral("%1").arg("%L1").replace("%L1","@yPoint"));
    // 填入点
    for (const auto &p : ptsLow)  labLow->append(p);
    for (const auto &p : ptsHigh) labHigh->append(p);

    // 5) 组图
    auto *chart = new QChart;
    chart->addSeries(series);
    chart->addSeries(labLow);
    chart->addSeries(labHigh);
    chart->legend()->setVisible(true);
    chart->setBackgroundRoundness(0);                  // 直角，不留圆角
    chart->setBackgroundVisible(false);                // 不显示背景矩形
    chart->setPlotAreaBackgroundVisible(false);        // 去掉绘图区边框
    chart->setMargins(QMargins(0,0,0,0));              // 让内容紧贴


    // X 轴：分类轴（MM-dd）
    auto *axisX = new QBarCategoryAxis;
    axisX->append(cats);

    // -------------------- 给X轴旋转一点角度，再把字体调小一点，来显示日期 --------------------
    axisX->setLabelsAngle(-45);
    QFont xf = axisX->labelsFont();
    xf.setPointSize(8);   // 固定为 8pt
    axisX->setLabelsFont(xf);

    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);
    labLow->attachAxis(axisX);
    labHigh->attachAxis(axisX);

    // Y 轴：温度
    if (!qIsFinite(minY) || !qIsFinite(maxY)) { minY = 0; maxY = 1; }
    double pad = qMax(1.0, (maxY - minY) * 0.1);
    auto *axisY = new QValueAxis;
//    axisY->setLabelFormat("%.1f");
    axisY->setLabelFormat("%d");    //剩余空间实在太小，生活所迫改为%d
    axisY->setRange(floor(minY - pad), ceil(maxY + pad));
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);
    labLow->attachAxis(axisY);
    labHigh->attachAxis(axisY);

    // 6) 视图
    auto *view = new QChartView(chart, parent);
    view->setRenderHint(QPainter::Antialiasing);
    view->setMinimumSize(400, 250); // 最小 400x250，和折线图视觉一致
    view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    return view;
}

// 从 DB 读取当前页 5 条并刷新
void MainScreenWidget::refreshAlarmPage()
{
    QVector<QtSQLop::AlarmRow> rows;
    const int offset = curPage_ * pageSize_;
    if (!QtSQLop::queryAlarmsPage(rows, pageSize_, offset)) {
        alarmTable_->clearContents();
        // 显示一行错误提示
        alarmTable_->setItem(0, 0, new QTableWidgetItem(QStringLiteral("查询失败")));
        alarmTable_->setItem(0, 1, new QTableWidgetItem(QtSQLop::lastError()));
        alarmTable_->setItem(0, 2, new QTableWidgetItem(QString()));
        for (int r=1; r<pageSize_; ++r)
            for (int c=0; c<3; ++c) alarmTable_->setItem(r, c, new QTableWidgetItem(QString()));
        return;
    }

    alarmTable_->clearContents();
    auto put = [&](int r, int c, const QString& s, Qt::Alignment al=Qt::AlignCenter){
        auto *it = new QTableWidgetItem(s);
        it->setTextAlignment(al);
        alarmTable_->setItem(r, c, it);
    };

    // 填数据（不足5条的行补空）
    for (int r = 0; r < pageSize_; ++r) {
        if (r < rows.size()) {
            const auto &x = rows[r];
            const char* tname = (x.alarm_type==1? " 温度 " : x.alarm_type==2? " 湿度 " : " 光照 ");
            const char* lname = (x.alarm_level==2? " 严重 " : " 一般 ");
            put(r, 0, tname);
            put(r, 1, lname);
            put(r, 2, x.alarm_time, Qt::AlignLeft | Qt::AlignVCenter);
        } else {
            put(r, 0, ""); put(r, 1, ""); put(r, 2, "");
        }
    }
}

// 每 5s 翻页（末页后回到第一页）
void MainScreenWidget::advanceAlarmPage()
{
    int total = QtSQLop::countAlarms();
    totalPages_ = qMax(1, (total + pageSize_ - 1) / pageSize_);
    if (curPage_ >= totalPages_) curPage_ = 0;
    else curPage_ = (curPage_ + 1) % totalPages_;
    refreshAlarmPage();
}


void MainScreenWidget::onLoginSuccess(int userId,const QString &account,const QString &nickname) {
    loggedIn_=true;
    qDebug()<<"当前用户:"<<userId<<account<<nickname;
    // 可以在右上角显示昵称，或保存到成员变量
}

QWidget* MainScreenWidget::makeDeviceTable(QWidget* parent)
{
    QTableWidget *tbl = new QTableWidget(parent);
    tbl->setColumnCount(3);
    QStringList headers; headers << "ID" << "设备名" << "接入时间";
    tbl->setHorizontalHeaderLabels(headers);

    // 外观
    QFont f = tbl->font();
    f.setPointSize(qMax(12, f.pointSize()));
    tbl->setFont(f);
    tbl->setShowGrid(true);
    tbl->setAlternatingRowColors(true);
    tbl->setSelectionMode(QAbstractItemView::NoSelection);
    tbl->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tbl->setFocusPolicy(Qt::NoFocus);

    auto *hh = tbl->horizontalHeader();
    hh->setStretchLastSection(true);
    hh->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    hh->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    hh->setSectionResizeMode(2, QHeaderView::Stretch);

    // 查询数据库
    QVector<QtSQLop::DeviceRow> devs;
    if (!QtSQLop::open() || !QtSQLop::queryDevices(devs)) {
        tbl->setRowCount(1);
        tbl->setItem(0,0,new QTableWidgetItem(QStringLiteral("查询失败")));
        tbl->setItem(0,1,new QTableWidgetItem(QtSQLop::lastError()));
        tbl->setItem(0,2,new QTableWidgetItem(QString()));
    } else {
        tbl->setRowCount(devs.size());
        for (int r = 0; r < devs.size(); ++r) {
            const auto &d = devs[r];
            const QString displayName = (d.device_type == 2)
                    ? QStringLiteral("模拟摄像头")
                    : d.device_name;

            auto put = [&](int c,const QString& s,Qt::Alignment al=Qt::AlignCenter){
                auto *it = new QTableWidgetItem(s);
                it->setTextAlignment(al);
                tbl->setItem(r,c,it);
            };
            put(0, QString::number(d.device_id));
            put(1, displayName);
            put(2, d.access_time, Qt::AlignLeft | Qt::AlignVCenter);
        }
        for (int r = 0; r < tbl->rowCount(); ++r) tbl->setRowHeight(r, 36);
    }

    return tbl;
}


void MainScreenWidget::applyQuadLayout()
{
    // 清理并按 2x2 重新摆回
    videoGrid->removeWidget(videoCard00);
    videoGrid->removeWidget(videoCard01);
    videoGrid->removeWidget(videoCard10);
    videoGrid->removeWidget(videoCard11);

    videoGrid->addWidget(videoCard00, 0, 0, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    videoGrid->addWidget(videoCard01, 0, 1, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    videoGrid->addWidget(videoCard10, 1, 0, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    videoGrid->addWidget(videoCard11, 1, 1, 1, 1, Qt::AlignLeft | Qt::AlignTop);


    // 恢复四分屏的间距/边距（原本是 0 边距、8 间距）
    videoGrid->setContentsMargins(0, 0, 0, 0);
    videoGrid->setSpacing(8);

    // 四格都可见
    videoCard00->setVisible(true);
    videoCard01->setVisible(true);
    videoCard10->setVisible(true);
    videoCard11->setVisible(true);

    if (vp00_) vp00_->applyMode(VideoViewport::Mode::Quad);
    if (vp01_) vp01_->applyMode(VideoViewport::Mode::Quad);
    if (vp10_) vp10_->applyMode(VideoViewport::Mode::Quad);
    if (vp11_) vp11_->applyMode(VideoViewport::Mode::Quad);
}

void MainScreenWidget::applySingleLayout()
{
    // 先移除，再让通道1独占 2×2（真正放大）
    videoGrid->removeWidget(videoCard00);
    videoGrid->removeWidget(videoCard01);
    videoGrid->removeWidget(videoCard10);
    videoGrid->removeWidget(videoCard11);

    // 让通道 1 合并 2×2 ，并 “居中对齐”
    videoGrid->addWidget(videoCard00, 0, 0, 2, 2, Qt::AlignCenter);

    // 单屏时尽量铺满，可以把间距调小一点点
    videoGrid->setContentsMargins(0, 0, 0, 0);
    videoGrid->setSpacing(4);

    // 其它通道隐藏
    videoCard00->setVisible(true);
    videoCard01->setVisible(false);
    videoCard10->setVisible(false);
    videoCard11->setVisible(false);

    if (vp00_) vp00_->applyMode(VideoViewport::Mode::Single);
    if (vp01_) vp01_->applyMode(VideoViewport::Mode::Single);
    if (vp10_) vp10_->applyMode(VideoViewport::Mode::Single);
    if (vp11_) vp11_->applyMode(VideoViewport::Mode::Single);
}


void MainScreenWidget::closeEvent(QCloseEvent* e)
{
    e->ignore();          // 不关闭“子窗口”（否则会只隐藏主界面）
    emit requestAppExit(); // 交给 WelcomeWidget 统一处理退出
}


bool MainScreenWidget::confirmExitAndFinalize()
{
    QMessageBox box(QMessageBox::Question,
                    QStringLiteral("确认退出"),
                    QStringLiteral("是否确定关闭监控系统？\n将保存当前视频段并退出。"),
                    QMessageBox::Yes | QMessageBox::No,
                    this);
    box.setDefaultButton(QMessageBox::No);
    // 保障可读性（全局白字样式时，QMessageBox 文本强制黑色）
    box.setStyleSheet(QStringLiteral(
        "QMessageBox, QMessageBox * { color: black; }"
        "QMessageBox QLabel        { color: black; }"
        "QMessageBox QPushButton   { color: black; }"
    ));

    if (box.exec() != QMessageBox::Yes) return false;

    // 退出前：让通道1（实时录制）同步收尾并入库
    if (auto live = videoCard00->findChild<LiveCameraTile*>()) {
        live->finalizeAndInsertToDb(/*deviceId=*/1);
    }
    return true;
}

bool MainScreenWidget::eventFilter(QObject* obj, QEvent* ev)
{
    if (ev->type() == QEvent::Close) {
        // 在主界面上弹确认
        QMessageBox box(QMessageBox::Question,
                        QStringLiteral("确认退出"),
                        QStringLiteral("是否确定退出？"),
                        QMessageBox::Yes | QMessageBox::No,
                        this);
        box.setDefaultButton(QMessageBox::No);
        // 强制黑字保证可读
        box.setStyleSheet(QStringLiteral(
            "QMessageBox, QMessageBox * { color: black; }"
            "QMessageBox QLabel        { color: black; }"
            "QMessageBox QPushButton   { color: black; }"
        ));

        if (box.exec() != QMessageBox::Yes) {
            // 拦截这次关闭
            QCloseEvent* ce = static_cast<QCloseEvent*>(ev);
            ce->ignore();
            return true;   // 事件已处理，停止向下分发
        }

        // 收尾并把最后一段写入 DB（与 closeEvent 同口径）
        LiveCameraTile* live = nullptr;
        if (videoCard00) {
            live = videoCard00->findChild<LiveCameraTile*>();
        }
        if (live) {
            live->finalizeAndInsertToDb();
        }

        // 放行关闭（让被过滤对象正常关闭）
        return false;
    }

    // 其他事件继续走父类默认处理
    return QWidget::eventFilter(obj, ev);
}


void MainScreenWidget::suspendForPlayback()
{
    // 1) 暂停四宫格中的 Demo 播放（释放 DirectShow 视频表面/句柄）
    if (videoWallBox) {
        const auto demos = videoWallBox->findChildren<DemoVideoTile*>();
        for (DemoVideoTile* d : demos) {
            d->stopAndRelease();
        }
    }
    // 2) 暂停实时“预览刷新”（但保留 CameraThread 录制）
    if (videoCard00) {
        if (auto live = videoCard00->findChild<LiveCameraTile*>()) {
            live->setPreviewPaused(true);
        }
    }
}

void MainScreenWidget::resumeAfterPlayback()
{
    // 1) 恢复实时预览刷新
    if (videoCard00) {
        if (auto live = videoCard00->findChild<LiveCameraTile*>()) {
            live->setPreviewPaused(false);
        }
    }
    // 2) 需要的话恢复 Demo（作业场景可只恢复 1 路或保持静态）
    if (videoWallBox) {
        const auto demos = videoWallBox->findChildren<DemoVideoTile*>();
        for (DemoVideoTile* d : demos) {
            d->resumePlay();
        }
    }
}
