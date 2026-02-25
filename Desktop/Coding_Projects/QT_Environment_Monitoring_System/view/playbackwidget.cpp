#include "playbackwidget.h"
#include "data/QtSQLop.h"
#include "tools/playthread.h"

#include <QPainter>
#include <QDateTime>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QDateEdit>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFileDialog>
#include <QMessageBox>
#include <QSlider>
#include <QComboBox>
#include <QDebug>
#include <QFile>
#include <QStandardPaths>

// ============ 构造/初始化 ============
PlaybackWidget::PlaybackWidget(QWidget *parent)
    : QWidget(parent),
      logoLab_(nullptr), titleLab_(nullptr), timeLab_(nullptr), userLab_(nullptr), btnLogout_(nullptr),
      dateEdit_(nullptr), btnToday_(nullptr), btnSearch_(nullptr), table_(nullptr),
      btnPrev_(nullptr), pageLab_(nullptr), btnNext_(nullptr),
      playerView_(nullptr), seekSlider_(nullptr), btnPlayPause_(nullptr),
      speedBox_(nullptr), modeBox_(nullptr), btnExport_(nullptr),
      playing_(false), curDurationMs_(0), curRow_(-1),
      pageIndex_(1), pageSize_(10), totalRows_(0), totalPages_(0)
{
    buildUI();

    // 顶部时钟
    connect(&clockTimer_, SIGNAL(timeout()), this, SLOT(onTickTime()));
    clockTimer_.start(1000);
    onTickTime();

    // 进度条定时器（100ms 刷新一次）
    connect(&progressTimer_, &QTimer::timeout, this, &PlaybackWidget::onProgressTick);
    progressTimer_.setInterval(100);
}

void PlaybackWidget::setCurrentUser(const QString &account, const QString &nickname)
{
    curUserAccount_  = account;
    curUserNickname_ = nickname;
    if (userLab_) userLab_->setText(QStringLiteral("当前用户：%1").arg(nickname));
}

void PlaybackWidget::bootstrap()
{
    if (!QtSQLop::open()) {
        QMessageBox::warning(this, QStringLiteral("数据库错误"),
                             QStringLiteral("无法打开数据库：%1").arg(QtSQLop::lastError()));
        return;
    }
    pageIndex_  = 1;
    filterDate_ = QDate(); // 不过滤
    refreshList();
    defaultPlayFirstIfAny();
}

void PlaybackWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    QPixmap bg(":/resources/images/bg_playback.png");
    if (!bg.isNull()) {
        p.drawPixmap(rect(), bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }
}

// ============ 顶部时钟 ============
void PlaybackWidget::onTickTime()
{
    if (timeLab_) timeLab_->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
}

// ============ 退出登录 ============
void PlaybackWidget::onLogoutClicked()
{
    stopPlayThread(true);
    if (!curUserAccount_.isEmpty()) {
        QtSQLop::setUserStatus(curUserAccount_, 0);
    }
    emit requestBackToMain();
}

// ============ 查询/翻页 ============
void PlaybackWidget::onQueryDateChanged() { filterDate_ = dateEdit_->date(); }

void PlaybackWidget::onQueryTodayClicked()
{
    dateEdit_->setDate(QDate::currentDate());
    filterDate_ = dateEdit_->date();
    pageIndex_ = 1;
    refreshList();
}

void PlaybackWidget::onSearchClicked()
{
    filterDate_ = dateEdit_->date();
    pageIndex_ = 1;
    refreshList();
}

void PlaybackWidget::onPrevPage()
{
    if (pageIndex_ > 1) { pageIndex_--; refreshList(); }
}

void PlaybackWidget::onNextPage()
{
    if (pageIndex_ < totalPages_) { pageIndex_++; refreshList(); }
}

void PlaybackWidget::onListDoubleClicked(int row, int col)
{
    Q_UNUSED(col);
    if (row >= 0 && row < table_->rowCount()) startPlayByRow(row);
}

// ============ 导出（实际保存=复制文件） ============
void PlaybackWidget::onExportClicked()
{
    if (curRow_ < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("当前未选择视频"));
        return;
    }
    const QString srcAbs = absPathOfRow(curRow_);
    if (srcAbs.isEmpty() || !QFileInfo::exists(srcAbs)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"),
                             QStringLiteral("源文件不存在：\n%1").arg(srcAbs));
        return;
    }

    // 默认文件名 = 原始视频文件名
    const QString baseName = QFileInfo(srcAbs).fileName();
    const QString defDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString defPath = QDir(defDir).filePath(baseName);

    QString dest = QFileDialog::getSaveFileName(
        this, QStringLiteral("另存为"),
        defPath,
        QStringLiteral("视频文件 (*.*)")
    );
    if (dest.isEmpty()) return;

    // 如果目标已存在，尝试删除再复制
    if (QFile::exists(dest)) {
        if (!QFile::remove(dest)) {
            QMessageBox::warning(this, QStringLiteral("导出失败"),
                                 QStringLiteral("无法覆盖目标文件：\n%1").arg(dest));
            return;
        }
    }

    if (!QFile::copy(srcAbs, dest)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"),
                             QStringLiteral("复制失败：\n%1\n→\n%2").arg(srcAbs, dest));
        return;
    }

    QMessageBox::information(this, QStringLiteral("已保存"),
                             QStringLiteral("文件已保存到：\n%1").arg(dest));
}

// ============ 内部：初始化 UI ============
void PlaybackWidget::buildUI()
{
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(16,16,16,16);
    root->setSpacing(10);

    // 顶部栏
    QWidget* topBar = new QWidget(this);
    QHBoxLayout* topLay = new QHBoxLayout(topBar);
    topLay->setContentsMargins(0,0,0,0);
    topLay->setSpacing(12);

    logoLab_  = new QLabel(topBar);
    logoLab_->setPixmap(QPixmap(":/resources/images/player03.png").scaled(32,32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    titleLab_ = new QLabel(QStringLiteral("视频回放"), topBar);
    timeLab_  = new QLabel("--:--:--", topBar);
    userLab_  = new QLabel(QStringLiteral("当前用户：-"), topBar);
    btnLogout_= new QPushButton(QStringLiteral("退出登录"), topBar);

    QFont tf = titleLab_->font(); tf.setPointSize(qMax(16, tf.pointSize()+6)); tf.setBold(true);
    titleLab_->setFont(tf);

    topLay->addWidget(logoLab_);
    topLay->addWidget(titleLab_);
    topLay->addStretch(1);
    topLay->addWidget(timeLab_);
    topLay->addSpacing(20);
    topLay->addWidget(userLab_);
    topLay->addSpacing(12);
    topLay->addWidget(btnLogout_);

    // 中部左右分栏
    QWidget* center = new QWidget(this);
    QHBoxLayout* cLay = new QHBoxLayout(center);
    cLay->setContentsMargins(0,0,0,0);
    cLay->setSpacing(12);

    // 左：播放区
    QWidget* leftPane = new QWidget(center);
    QVBoxLayout* lLay = new QVBoxLayout(leftPane);
    lLay->setContentsMargins(0,0,0,0);
    lLay->setSpacing(8);

    playerView_ = new QLabel(leftPane);
    playerView_->setMinimumSize(640, 360);
    playerView_->setAlignment(Qt::AlignCenter);
    playerView_->setScaledContents(true);
    lLay->addWidget(playerView_, 1);

    // 右：列表区
    QWidget* rightPane = new QWidget(center);
    QVBoxLayout* rLay = new QVBoxLayout(rightPane);
    rLay->setContentsMargins(0,0,0,0);
    rLay->setSpacing(6);

    QWidget* queryBar = new QWidget(rightPane);
    QHBoxLayout* qLay = new QHBoxLayout(queryBar);
    qLay->setContentsMargins(0,0,0,0);
    qLay->setSpacing(6);

    dateEdit_  = new QDateEdit(QDate::currentDate(), queryBar);
    dateEdit_->setCalendarPopup(true);
    btnToday_  = new QPushButton(QStringLiteral("今天"), queryBar);
    btnSearch_ = new QPushButton(QStringLiteral("查询"), queryBar);

    qLay->addWidget(dateEdit_);
    qLay->addWidget(btnToday_);
    qLay->addWidget(btnSearch_);
    qLay->addStretch(1);

    table_ = new QTableWidget(rightPane);
    table_->setColumnCount(3);
    QStringList hdr; hdr << QStringLiteral("开始时间") << QStringLiteral("时长(s)") << QStringLiteral("名称");
    table_->setHorizontalHeaderLabels(hdr);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setShowGrid(true);

    table_->setAlternatingRowColors(true);
    {
        QFont f = table_->font();
        f.setPointSize(qMax(14, f.pointSize() + 6));   // 行文字更大
        table_->setFont(f);

        QFont hf = table_->horizontalHeader()->font();
        hf.setPointSize(qMax(14, hf.pointSize() + 6)); // 表头文字更大
        table_->horizontalHeader()->setFont(hf);
    }

    // ★ 行高再提高一点 + padding
    table_->verticalHeader()->setDefaultSectionSize(56);
    table_->setStyleSheet(R"(
        QTableWidget::item        { padding: 10px 8px; }
        QHeaderView::section      { padding: 10px 8px; }
    )");

    QWidget* pageBar = new QWidget(rightPane);
    QHBoxLayout* pLay = new QHBoxLayout(pageBar);
    pLay->setContentsMargins(0,0,0,0);
    pLay->setSpacing(6);

    btnPrev_ = new QPushButton(QStringLiteral("上一页"), pageBar);
    pageLab_ = new QLabel(QStringLiteral("第 1 / 1 页"), pageBar);
    btnNext_ = new QPushButton(QStringLiteral("下一页"), pageBar);

    pLay->addStretch(1);
    pLay->addWidget(btnPrev_);
    pLay->addWidget(pageLab_);
    pLay->addWidget(btnNext_);
    pLay->addStretch(1);

    rLay->addWidget(queryBar);
    rLay->addWidget(table_, 1);
    rLay->addWidget(pageBar);

    cLay->addWidget(leftPane, 2);
    cLay->addWidget(rightPane, 1);

    // 底部控制条
    QWidget* ctrlBar = new QWidget(this);
    QHBoxLayout* bLay = new QHBoxLayout(ctrlBar);
    bLay->setContentsMargins(0,0,0,0);
    bLay->setSpacing(10);

    seekSlider_  = new QSlider(Qt::Horizontal, ctrlBar);
    seekSlider_->setEnabled(false);              // ★ 不可拖动，只显示
    seekSlider_->setRange(0, 0);
    seekSlider_->setValue(0);

    btnPlayPause_ = new QPushButton(QStringLiteral("播放"), ctrlBar);
    speedBox_     = new QComboBox(ctrlBar);
    speedBox_->addItems(QStringList() << "0.5x" << "1.0x" << "1.5x" << "2.0x");
    speedBox_->setCurrentIndex(1);

    modeBox_      = new QComboBox(ctrlBar);
    modeBox_->addItems(QStringList() << QStringLiteral("单视频循环")
                                     << QStringLiteral("播完暂停")
                                     << QStringLiteral("按顺序播放"));
    btnExport_    = new QPushButton(QStringLiteral("导出"), ctrlBar);

    bLay->addWidget(seekSlider_, 1);
    bLay->addWidget(btnPlayPause_);
    bLay->addSpacing(20);
    bLay->addWidget(new QLabel(QStringLiteral("倍速："), ctrlBar));
    bLay->addWidget(speedBox_);
    bLay->addSpacing(20);
    bLay->addWidget(new QLabel(QStringLiteral("模式："), ctrlBar));
    bLay->addWidget(modeBox_);
    bLay->addStretch(1);
    bLay->addWidget(btnExport_);

    // 装配
    QVBoxLayout* rootLay = root;
    rootLay->addWidget(topBar);
    rootLay->addWidget(center, 1);
    rootLay->addWidget(ctrlBar);

    // 信号槽
    connect(btnLogout_,  &QPushButton::clicked, this, &PlaybackWidget::onLogoutClicked);
    connect(dateEdit_,   &QDateEdit::dateChanged, this, &PlaybackWidget::onQueryDateChanged);
    connect(btnToday_,   &QPushButton::clicked,   this, &PlaybackWidget::onQueryTodayClicked);
    connect(btnSearch_,  &QPushButton::clicked,   this, &PlaybackWidget::onSearchClicked);
    connect(btnPrev_,    &QPushButton::clicked,   this, &PlaybackWidget::onPrevPage);
    connect(btnNext_,    &QPushButton::clicked,   this, &PlaybackWidget::onNextPage);
    connect(table_, &QTableWidget::cellDoubleClicked, this, &PlaybackWidget::onListDoubleClicked);

    connect(btnPlayPause_, &QPushButton::clicked, this, &PlaybackWidget::onPlayPause);
    connect(speedBox_,     QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PlaybackWidget::onSpeedChanged);
    connect(modeBox_,      QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PlaybackWidget::onPlayModeChanged);
    connect(btnExport_,    &QPushButton::clicked, this, &PlaybackWidget::onExportClicked);
}

// ============ 列表刷新 ============
void PlaybackWidget::refreshList()
{
    table_->setRowCount(0);
    totalRows_  = 0;
    totalPages_ = 1;

    QVector<QtSQLop::VideoRow> rows;
    bool ok = false;
    if (filterDate_.isValid()) {
        ok = QtSQLop::queryVideosByDatePaged(rows, filterDate_, pageIndex_, pageSize_, &totalRows_);
    } else {
        ok = QtSQLop::queryVideosPaged(rows, pageIndex_, pageSize_, &totalRows_);
    }
    if (!ok) {
        qWarning() << "[PlaybackWidget] query failed:" << QtSQLop::lastError();
    }

    totalPages_ = (totalRows_ + pageSize_ - 1) / pageSize_;
    if (totalPages_ <= 0) totalPages_ = 1;
    if (pageIndex_ > totalPages_) pageIndex_ = totalPages_;
    updatePageLabel();

    table_->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const QtSQLop::VideoRow &r = rows.at(i);
        QTableWidgetItem* c0 = new QTableWidgetItem(r.record_start_time);
        QTableWidgetItem* c1 = new QTableWidgetItem(QString::number(r.duration_s));
        QTableWidgetItem* c2 = new QTableWidgetItem(r.video_name);
        c2->setData(Qt::UserRole, r.video_path); // 相对路径
        table_->setItem(i, 0, c0);
        table_->setItem(i, 1, c1);
        table_->setItem(i, 2, c2);
    }

    table_->resizeColumnsToContents();
    table_->horizontalHeader()->setStretchLastSection(true);
}

void PlaybackWidget::updatePageLabel()
{
    pageLab_->setText(QStringLiteral("第 %1 / %2 页").arg(pageIndex_).arg(totalPages_));
}

// ============ 默认开播第一条 ============
void PlaybackWidget::defaultPlayFirstIfAny()
{
    if (table_->rowCount() > 0) {
        table_->setCurrentCell(0, 0);
        startPlayByRow(0);
        // 按钮显示“暂停”
        playing_ = true;
        btnPlayPause_->setText(QStringLiteral("暂停"));
        return;
    }

    // 空列表 → 清空状态
    stopPlayThread(true);
    curRow_ = -1;
    playing_ = false;
    curDurationMs_ = 0;
    seekSlider_->setRange(0, 0);
    seekSlider_->setValue(0);
    btnPlayPause_->setText(QStringLiteral("播放"));
}

// ============ 按行启动播放 ============
void PlaybackWidget::startPlayByRow(int row)
{
    if (row < 0 || row >= table_->rowCount()) return;
    curRow_ = row;

    // 从列表读时长（秒）→ 毫秒
    bool ok = false;
    int dur_s = table_->item(row, 1)->text().toInt(&ok);
    curDurationMs_ = (ok ? dur_s : 0) * 1000;

    const QString abs = absPathOfRow(row);
    startPlayFile(abs);
}

QString PlaybackWidget::absPathOfRow(int row) const
{
    if (row < 0 || row >= table_->rowCount()) return QString();
    QTableWidgetItem* c2 = table_->item(row, 2);
    if (!c2) return QString();
    const QString rel = c2->data(Qt::UserRole).toString();
    if (rel.isEmpty()) return QString();
    const QDir bin(QCoreApplication::applicationDirPath());
    return QDir::toNativeSeparators(bin.absoluteFilePath(rel));
}

// ============ 真正启动播放 ============
void PlaybackWidget::startPlayFile(const QString& absPath)
{
    stopPlayThread(true);

    if (absPath.isEmpty() || !QFileInfo::exists(absPath)) {
        QMessageBox::warning(this, QStringLiteral("播放失败"),
                             QStringLiteral("文件不存在：\n%1").arg(absPath));
        return;
    }

    dec_ = new PlayThread(absPath, this);
    dec_->setPlaybackRate(curRate_);

    connect(dec_, &PlayThread::frameReady, this, &PlaybackWidget::onFrameReady, Qt::QueuedConnection);
    connect(dec_, &PlayThread::finished,   this, &PlaybackWidget::onThreadFinished, Qt::QueuedConnection);
    connect(dec_, &PlayThread::errorOccured, this, [](const QString& m){ qWarning() << "[playback]" << m; });

    frameLimiter_.restart();
    dec_->start();

    // UI 状态
    playing_ = true;
    btnPlayPause_->setText(QStringLiteral("暂停"));

    // 进度条初始化并启动定时器
    seekSlider_->setRange(0, qMax(0, curDurationMs_));
    seekSlider_->setValue(0);
    progressTimer_.start();
}

// ============ 停止播放线程 ============
void PlaybackWidget::stopPlayThread(bool wait)
{
    progressTimer_.stop(); // 停止进度条
    if (!dec_) return;

    dec_->requestInterruption();
    dec_->setPaused(false);
    if (wait && dec_->isRunning()) dec_->wait();
    dec_->deleteLater();
    dec_ = nullptr;
}

// ============ 解码线程回调 ============
void PlaybackWidget::onFrameReady(const QImage& img)
{
    if (frameLimiter_.isValid() && frameLimiter_.elapsed() < 33) return;
    frameLimiter_.restart();
    if (playerView_) playerView_->setPixmap(QPixmap::fromImage(img));
}

void PlaybackWidget::onThreadFinished()
{
    progressTimer_.stop();
    if (curDurationMs_ > 0) seekSlider_->setValue(curDurationMs_);

    const int mode = modeBox_->currentIndex(); // 0=单循环 1=播完暂停 2=顺序
    if (mode == 0) {
        if (curRow_ >= 0) startPlayByRow(curRow_);   // 重播
    } else if (mode == 1) {
        playing_ = false;
        btnPlayPause_->setText(QStringLiteral("播放"));
    } else {
        int nextRow = curRow_ + 1;
        if (nextRow < table_->rowCount()) startPlayByRow(nextRow);
        else if (pageIndex_ < totalPages_) { pageIndex_++; refreshList(); defaultPlayFirstIfAny(); }
        else { playing_ = false; btnPlayPause_->setText(QStringLiteral("播放")); }
    }
}

// ============ 播放/暂停 ============
void PlaybackWidget::onPlayPause()
{
    if (!dec_) return;
    playing_ = !playing_;
    btnPlayPause_->setText(playing_ ? QStringLiteral("暂停") : QStringLiteral("播放"));
    dec_->setPaused(!playing_);
    if (playing_) progressTimer_.start();
    else          progressTimer_.stop();
}

// ============ 倍速 / 模式 ============
void PlaybackWidget::onSpeedChanged(int idx)
{
    static const double rates[] = {0.5, 1.0, 1.5, 2.0};
    curRate_ = rates[qBound(0, idx, 3)];
    if (dec_) dec_->setPlaybackRate(curRate_);
}

void PlaybackWidget::onPlayModeChanged(int idx)
{
    Q_UNUSED(idx);
}

// ============ 进度条定时器：仅显示用 ============
void PlaybackWidget::onProgressTick()
{
    if (!playing_ || curDurationMs_ <= 0) return;

    int v = seekSlider_->value();
    // 依据倍速粗略推进：100ms * 倍速
    const int step = int(100 * curRate_);
    v = qMin(curDurationMs_, v + step);
    seekSlider_->setValue(v);

    if (v >= curDurationMs_) {
        progressTimer_.stop();
    }
}

void PlaybackWidget::setDefaultPauseOnFinish()
{
    if (modeBox_) modeBox_->setCurrentIndex(1);
}
