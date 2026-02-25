#include "SetUpWidget.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFile>
#include <QTemporaryFile>
#include <QStorageInfo>
#include <QSettings>
#include <QApplication>
#include <QCameraInfo>  //QT5.9.8

// ---------------- ctor ----------------
SetUpWidget::SetUpWidget(QWidget *parent) : QWidget(parent)
{
    initUI();
    initQss();
    loadFromConfig();   // 如果没有配置，自动调用 loadDefaults();
}

void SetUpWidget::paintEvent(QPaintEvent *e)
{
    QWidget::paintEvent(e);
    static QPixmap bg(":/resources/images/背景2.png");   // 资源图，只加载一次
    QPainter p(this);

    // 等比例铺满并裁剪
    QPixmap scaled = bg.scaled(size(),
                               Qt::KeepAspectRatioByExpanding,
                               Qt::SmoothTransformation);
    const QPoint topLeft((width() - scaled.width()) / 2,
                         (height() - scaled.height()) / 2);
    p.drawPixmap(topLeft, scaled);
}


// ---------------- UI build ----------------
void SetUpWidget::initUI()
{
    setWindowTitle(QStringLiteral("设置页面"));
    resize(1200, 630);

    rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(24, 24, 24, 24);
    rootLay->setSpacing(18);
    this->setWindowIcon(QIcon(":/resources/images/player03.png"));

    // 顶部标题
    auto *title = new QLabel(QStringLiteral(""), this);
    title->setObjectName("SetupTitle");
    title->setAlignment(Qt::AlignHCenter);
    rootLay->addWidget(title);

    buildVideoGroup();
    buildCameraGroup();
    buildThresholdGroup();
    buildCOMGroup();
    buildButtons();

    rootLay->addStretch();

}

void SetUpWidget::initQss()
{
    setObjectName("SetupWidget");
    // 加载资源样式
//    QFile qss(":/resources/index.qss");
//    if (qss.open(QFile::ReadOnly)) setStyleSheet(qss.readAll());

    // 放大整页字体（按点值缩放，更适配高DPI）
    QFont f = font();
    f.setPointSizeF(f.pointSizeF() * 1.25);
    setFont(f);                                // 会传递给子控件（未单独设字体者）

    // 仅把本页的 Label（含分组标题）设为白色
    setStyleSheet(styleSheet() + R"(
        QWidget#SetupWidget QLabel { color:#fff; }
        QWidget#SetupWidget QGroupBox::title { color:#fff; }
    )");

}

void SetUpWidget::buildVideoGroup()
{
    videoGroup = new QGroupBox(QStringLiteral("视频设置"), this);
    auto *g = new QGridLayout(videoGroup);
    g->setContentsMargins(12, 12, 12, 12);
    g->setHorizontalSpacing(12);
    g->setVerticalSpacing(10);

    // 1) 视频存储位置 + 浏览按钮
    auto *labDir = new QLabel(QStringLiteral("视频存储位置"), videoGroup);
    editVideoDir = new QLineEdit(videoGroup);
    editVideoDir->setReadOnly(true);
    btnBrowseDir = new QPushButton(QStringLiteral("..."), videoGroup);
    btnBrowseDir->setFixedWidth(40);
    connect(btnBrowseDir, &QPushButton::clicked, this, &SetUpWidget::onBrowseVideoDir);

    g->addWidget(labDir,       0, 0);
    g->addWidget(editVideoDir, 0, 1);
    g->addWidget(btnBrowseDir, 0, 2);

    // 2) 单个视频时间（切片时长）
    auto *labSeg = new QLabel(QStringLiteral("单个视频时间"), videoGroup);
    comboInterval = new QComboBox(videoGroup);
    comboInterval->addItem(QStringLiteral("30秒"), 30);
    comboInterval->addItem(QStringLiteral("1分钟"), 60);
    comboInterval->addItem(QStringLiteral("2分钟"), 120);

    g->addWidget(labSeg,        1, 0);
    g->addWidget(comboInterval, 1, 1, 1, 2);

    videoGroup->setLayout(g);
    rootLay->addWidget(videoGroup);
}

void SetUpWidget::buildCameraGroup()
{
    cameraGroup = new QGroupBox(QStringLiteral("摄像头设置"), this);
    auto *h = new QHBoxLayout(cameraGroup);
    h->setContentsMargins(12, 12, 12, 12);
    h->setSpacing(12);

    auto *labCam = new QLabel(QStringLiteral("摄像头配置"), cameraGroup);
    comboCamera = new QComboBox(cameraGroup);
    btnRefreshCam = new QPushButton(QStringLiteral("刷新"), cameraGroup);

    h->addWidget(labCam);
    h->addWidget(comboCamera, 1);
    h->addWidget(btnRefreshCam);

    connect(btnRefreshCam, &QPushButton::clicked, this, &SetUpWidget::onRefreshCameras);
    onRefreshCameras();  // 初次填充

    rootLay->addWidget(cameraGroup);
}

static void setupSpin(QDoubleSpinBox *sp, double min, double max, double def)
{
    sp->setRange(min, max);
    sp->setDecimals(0);      // 只允许整数
    sp->setSingleStep(1);
    sp->setValue(def);
    sp->setAlignment(Qt::AlignRight);
}

void SetUpWidget::buildThresholdGroup()
{
    thGroup = new QGroupBox(QStringLiteral("告警阈值设置"), this);
    auto *g = new QGridLayout(thGroup);
    g->setContentsMargins(12, 12, 12, 12);
    g->setHorizontalSpacing(12);
    g->setVerticalSpacing(10);

    // 光照阈值（int）
    auto *labLux = new QLabel(QStringLiteral("光照告警阈值"), thGroup);
    spinLuxWarn = new QDoubleSpinBox(thGroup);
    spinLuxUrg  = new QDoubleSpinBox(thGroup);
    setupSpin(spinLuxWarn, 0, 100000, 200);
    setupSpin(spinLuxUrg , 0, 100000, 100);
    g->addWidget(labLux,      0, 0);
    g->addWidget(spinLuxWarn, 0, 1);
    g->addWidget(spinLuxUrg,  0, 2);

    // 温度阈值（int）
    auto *labTemp = new QLabel(QStringLiteral("温度告警阈值"), thGroup);
    spinTempWarn = new QDoubleSpinBox(thGroup);
    spinTempUrg  = new QDoubleSpinBox(thGroup);
    setupSpin(spinTempWarn, -20, 80, 30);
    setupSpin(spinTempUrg , -20, 80, 35);
    g->addWidget(labTemp,      1, 0);
    g->addWidget(spinTempWarn, 1, 1);
    g->addWidget(spinTempUrg,  1, 2);

    // 湿度阈值（int）
    auto *labHumi = new QLabel(QStringLiteral("湿度告警阈值"), thGroup);
    spinHumiWarn = new QDoubleSpinBox(thGroup);
    spinHumiUrg  = new QDoubleSpinBox(thGroup);
    setupSpin(spinHumiWarn, 0, 100, 65);
    setupSpin(spinHumiUrg , 0, 100, 70);
    g->addWidget(labHumi,      2, 0);
    g->addWidget(spinHumiWarn, 2, 1);
    g->addWidget(spinHumiUrg,  2, 2);

    thGroup->setLayout(g);
    rootLay->addWidget(thGroup);
}

void SetUpWidget::buildButtons()
{
    btnBar = new QWidget(this);
    auto *h = new QHBoxLayout(btnBar);
    h->setContentsMargins(0, 8, 0, 0);
    h->addStretch();

    btnOk = new QPushButton(QStringLiteral("确定"), btnBar);
    btnCancel = new QPushButton(QStringLiteral("取消"), btnBar);
    h->addWidget(btnOk);
    h->addSpacing(18);
    h->addWidget(btnCancel);

    connect(btnOk,     &QPushButton::clicked, this, &SetUpWidget::onConfirmClicked);
    connect(btnCancel, &QPushButton::clicked, this, &SetUpWidget::onCancelClicked);

    rootLay->addWidget(btnBar);
}

void SetUpWidget::buildCOMGroup()
{
    comGroup = new QGroupBox(QStringLiteral("串口设置"), this);
    auto *h = new QHBoxLayout(comGroup);
    h->setContentsMargins(12, 12, 12, 12);
    h->setSpacing(12);

    auto *labCom  = new QLabel(QStringLiteral("端口"), comGroup);
    comboCom      = new QComboBox(comGroup);
    btnRefreshCom = new QPushButton(QStringLiteral("刷新"), comGroup);

    auto *labBaud = new QLabel(QStringLiteral("波特率"), comGroup);
    comboBaud     = new QComboBox(comGroup);
    comboBaud->addItems(QStringList() << "115200" << "57600" << "38400" << "19200" << "9600");

    h->addWidget(labCom);
    h->addWidget(comboCom, 1);
    h->addWidget(btnRefreshCom);
    h->addSpacing(18);
    h->addWidget(labBaud);
    h->addWidget(comboBaud);

    // 刷新可用串口
    auto refreshPorts = [this]()
    {
        comboCom->clear();
        const auto ports = QSerialPortInfo::availablePorts();
        for (const auto &p : ports) {
            comboCom->addItem(QString("%1 (%2)").arg(p.portName(), p.description()),
                              p.portName()); // data: 真实端口名
        }
    };
    connect(btnRefreshCom, &QPushButton::clicked, this, refreshPorts);
    refreshPorts(); // 初次填充

    rootLay->addWidget(comGroup);
}


// ---------------- slots ----------------
void SetUpWidget::onBrowseVideoDir()
{
    QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择视频存储目录"), editVideoDir->text());
    if (!dir.isEmpty()) editVideoDir->setText(QDir::toNativeSeparators(dir));
}

void SetUpWidget::onRefreshCameras()
{
    comboCamera->clear();
    const auto cams = QCameraInfo::availableCameras();
    for (int i = 0; i < cams.size(); ++i) {
        comboCamera->addItem(cams.at(i).description(), i);
    }
}

void SetUpWidget::onConfirmClicked()
{
    // 二次确认
    QMessageBox box(QMessageBox::Question,
                    QStringLiteral("确认保存"),
                    QStringLiteral("是否确认保存当前设置？"),
                    QMessageBox::Yes | QMessageBox::No,
                    this);
    box.setDefaultButton(QMessageBox::Yes);
    // =============== 在对话框自身设置局部样式，覆盖父窗口传下来的白色 ===============
    box.setStyleSheet(QStringLiteral(
        "QMessageBox, QMessageBox * { color: black; }"
        "QMessageBox QLabel        { color: black; }"
        "QMessageBox QPushButton   { color: black; }"
    ));

    auto ret = static_cast<QMessageBox::StandardButton>(box.exec());

    if (ret != QMessageBox::Yes) return;

    RecordingSettings s = collectFromUI();
    ValidationResult vr = validate(s);
    if (!vr.ok) {
        QString msg;
        for (auto it = vr.errors.cbegin(); it != vr.errors.cend(); ++it) {
            msg += QString("• %1：%2\n").arg(it.key(), it.value());
        }

        {
            QMessageBox w(QMessageBox::Warning,
                          QStringLiteral("配置无效"),
                          msg.trimmed(),
                          QMessageBox::Ok,
                          this);
            w.setStyleSheet(QStringLiteral(
                "QMessageBox, QMessageBox * { color: black; }"
                "QMessageBox QLabel        { color: black; }"
                "QMessageBox QPushButton   { color: black; }"
            ));
            w.exec();
        }
        return;
    }

    if (!saveToConfig(s)) {
        {
            QMessageBox w(QMessageBox::Warning,
                          QStringLiteral("保存失败"),
                          QStringLiteral("写入文件时发生错误"),
                          QMessageBox::Ok,
                          this);
            w.setStyleSheet(QStringLiteral(
                "QMessageBox, QMessageBox * { color: black; }"
                "QMessageBox QLabel        { color: black; }"
                "QMessageBox QPushButton   { color: black; }"
            ));
            w.exec();
        }
        return;
    }

    emit settingsAccepted(s);
    close();
}

void SetUpWidget::onCancelClicked()
{
    close();
}

// ---------------- data IO ----------------
RecordingSettings SetUpWidget::collectFromUI() const
{
    RecordingSettings s;
    s.videoDir    = editVideoDir->text().trimmed();
    s.intervalSec = comboInterval->currentData().toInt();
    s.cameraIndex = comboCamera->currentIndex();

    s.luxWarn   = spinLuxWarn->value();
    s.luxUrgent = spinLuxUrg->value();
    s.tempWarn  = spinTempWarn->value();
    s.tempUrgent= spinTempUrg->value();
    s.humiWarn  = spinHumiWarn->value();
    s.humiUrgent= spinHumiUrg->value();

    // 串口收集
    s.comName = (comboCom && comboCom->currentIndex() >= 0)
                ? comboCom->currentData().toString() : QString();
    s.baud    = comboBaud ? comboBaud->currentText().toInt() : 115200;

    return s;
}

void SetUpWidget::fillToUI(const RecordingSettings &s)
{
    editVideoDir->setText(s.videoDir);

    int idx = comboInterval->findData(s.intervalSec);
    if (idx >= 0) comboInterval->setCurrentIndex(idx);

    if (s.cameraIndex >= 0 && s.cameraIndex < comboCamera->count())
        comboCamera->setCurrentIndex(s.cameraIndex);

    spinLuxWarn ->setValue(s.luxWarn);
    spinLuxUrg  ->setValue(s.luxUrgent);
    spinTempWarn->setValue(s.tempWarn);
    spinTempUrg ->setValue(s.tempUrgent);
    spinHumiWarn->setValue(s.humiWarn);
    spinHumiUrg ->setValue(s.humiUrgent);

    // ===  串口回填 ===
    if (comboCom) {
        for (int i = 0; i < comboCom->count(); ++i) {
            if (comboCom->itemData(i).toString() == s.comName) {
                comboCom->setCurrentIndex(i);
                break;
            }
        }
    }
    if (comboBaud) {
        int j = comboBaud->findText(QString::number(s.baud));
        if (j >= 0) comboBaud->setCurrentIndex(j);
    }
}


void SetUpWidget::loadFromConfig()
{
    const QString ini = QString::fromUtf8(CONFIG_INI_PATH);
    QSettings s(ini, QSettings::IniFormat);

    // 如果没有任何配置（第一次运行），走默认
    if (!QFile::exists(ini) || s.allKeys().isEmpty()) {
        loadDefaults();
        return;
    }

    RecordingSettings r;
    // paths
    r.videoDir = s.value("paths/video_dir", "").toString();

    // capture
    r.intervalSec = s.value("capture/interval_sec", 60).toInt(); // 30/60/120
    r.cameraIndex = s.value("capture/camera_index", 0).toInt();

    // thresholds（整数）
    r.luxWarn    = s.value("thresholds/lux_warn",    200).toInt();
    r.luxUrgent  = s.value("thresholds/lux_urgent",  100).toInt();
    r.tempWarn   = s.value("thresholds/temp_warn",    30).toInt();
    r.tempUrgent = s.value("thresholds/temp_urgent",  35).toInt();
    r.humiWarn   = s.value("thresholds/humi_warn",    65).toInt();
    r.humiUrgent = s.value("thresholds/humi_urgent",  70).toInt();

    // 串口
    r.comName = s.value("serial/com_name", "").toString();
    r.baud    = s.value("serial/baud",     115200).toInt();


    // 将读取到的值回填到控件
    fillToUI(r);
}


bool SetUpWidget::saveToConfig(const RecordingSettings& r)
{
    QSettings s(QString::fromUtf8(CONFIG_INI_PATH), QSettings::IniFormat);

    s.setValue("general/first_run", false);

    s.setValue("paths/video_dir", r.videoDir);

    s.setValue("capture/interval_sec", r.intervalSec);
    s.setValue("capture/camera_index", r.cameraIndex);

    s.setValue("thresholds/lux_warn",    int(r.luxWarn));
    s.setValue("thresholds/lux_urgent",  int(r.luxUrgent));
    s.setValue("thresholds/temp_warn",   int(r.tempWarn));
    s.setValue("thresholds/temp_urgent", int(r.tempUrgent));
    s.setValue("thresholds/humi_warn",   int(r.humiWarn));
    s.setValue("thresholds/humi_urgent", int(r.humiUrgent));

    s.setValue("serial/com_name", r.comName);
    s.setValue("serial/baud",     r.baud);

    s.sync(); // 立刻落盘
    return (s.status() == QSettings::NoError);
}


void SetUpWidget::loadDefaults()
{
    RecordingSettings s;
    s.videoDir = QString::fromUtf8(CONFIG_VIDEO_PATH);//自动创建一个在项目内的目录
    s.intervalSec = 60;
    s.cameraIndex = (comboCamera->count() > 0 ? 0 : -1);
    s.luxWarn = 200;   s.luxUrgent = 100;
    s.tempWarn = 30;   s.tempUrgent = 35;
    s.humiWarn = 65;   s.humiUrgent = 70;

    if (comboCom && comboCom->count() > 0)  //默认串口
        s.comName = comboCom->itemData(0).toString();
    s.baud = 115200;

    fillToUI(s);
}


// ---------------- validation ----------------
ValidationResult SetUpWidget::validate(const RecordingSettings &s) const
{
    ValidationResult vr; vr.ok = true;

    QString why;
    if (!isDirWritable(s.videoDir, &why)) {
        vr.ok = false; vr.errors.insert(QStringLiteral("视频存储位置"), why);
    }
    if (!isCameraUsable(s.cameraIndex, &why)) {
        vr.ok = false; vr.errors.insert(QStringLiteral("摄像头配置"), why);
    }
    if (!isThresholdsValid(s, &why)) {
        vr.ok = false; vr.errors.insert(QStringLiteral("告警阈值"), why);
    }
    if (!isComUsableQuick(s.comName, s.baud, &why)) {
        vr.ok = false; vr.errors.insert(QStringLiteral("串口设置"), why);
    }
    return vr;
}

bool SetUpWidget::isDirWritable(const QString &dir, QString *why) const
{
    if (dir.isEmpty()) { if (why) *why = QStringLiteral("未选择目录"); return false; }
    QDir d(dir);
    if (!d.exists()) {
        if (!d.mkpath(".")) { if (why) *why = QStringLiteral("目录不存在且创建失败"); return false; }
    }
    // 可写测试：创建一个临时文件再删除
    QTemporaryFile tf(d.filePath(".__testXXXXXX"));
    if (!tf.open()) { if (why) *why = QStringLiteral("目录不可写"); return false; }
    tf.close(); QFile::remove(tf.fileName());

    // 检查剩余空间
    QStorageInfo st(d);
    if (st.isValid() && st.bytesAvailable() < (1LL<<30)) { // < 1GB
        if (why) *why = QStringLiteral("磁盘剩余空间不足 1GB");
    }
    return true;
}

bool SetUpWidget::isCameraUsable(int index, QString *why) const
{
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    const int n = QMediaDevices::videoInputs().size();
#else
    const int n = QCameraInfo::availableCameras().size();
#endif
    if (n == 0) { if (why) *why = QStringLiteral("未检测到任何摄像头"); return false; }
    if (index < 0 || index >= n) { if (why) *why = QStringLiteral("所选摄像头索引无效"); return false; }
    return true; // 深度校验（能否打开/取首帧）可以在录制模块里做
}

bool SetUpWidget::isThresholdsValid(const RecordingSettings &s, QString *why) const
{
    // why 是“错误原因输出参数”，用来在修改后提供给调用isThresholdsValid()的函数，展示错误信息
    if (s.luxWarn < s.luxUrgent)  {
        if (why) *why = QStringLiteral("【光照】一般告警阈值应【大于】严重告警阈值");
        return false;
    }
    if (s.tempWarn > s.tempUrgent){
        if (why) *why = QStringLiteral("【温度】一般告警阈值应【小于】严重告警阈值");
        return false;
    }
    if (s.humiWarn > s.humiUrgent){
        if (why) *why = QStringLiteral("【湿度】一般告警阈值应【小于】严重告警阈值");
        return false;
    }
    return true;
}

bool SetUpWidget::isComUsableQuick(const QString& name, int baud, QString* why) const
{
    if (name.isEmpty()) { if (why) *why = QStringLiteral("未选择串口"); return false; }
    QSerialPort sp;
    sp.setPortName(name);
    sp.setBaudRate(baud);
    sp.setDataBits(QSerialPort::Data8);
    sp.setParity(QSerialPort::NoParity);
    sp.setStopBits(QSerialPort::OneStop);
    sp.setFlowControl(QSerialPort::NoFlowControl);
    if (!sp.open(QIODevice::ReadWrite)) {
        if (why) *why = QStringLiteral("打开失败：%1").arg(sp.errorString());
        return false;
    }
    sp.close();
    return true;
}


