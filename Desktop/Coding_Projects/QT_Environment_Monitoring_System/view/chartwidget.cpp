#include "chartwidget.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QDateTime>
#include "data/QtSQLop.h"
#include <QSettings>
#include "data/alarmmanager.h"


// 构造函数：初始化图表和定时器（不会默认打开串口）
ChartWidget::ChartWidget(QWidget *parent)
    : QMainWindow(parent),
      serial_(new QSerialPort(this))
{
    // 不设固定 COM4，延迟到 openWith()
    serial_->setBaudRate(115200);
    serial_->setDataBits(QSerialPort::Data8);
    serial_->setParity(QSerialPort::NoParity);
    serial_->setStopBits(QSerialPort::OneStop);
    serial_->setFlowControl(QSerialPort::NoFlowControl);

    // 定时器
    pollTimer_ = new QTimer(this);
    pollTimer_->setInterval(30000);
    connect(pollTimer_, &QTimer::timeout, this, &ChartWidget::pollTemHumiLux);

    axisTimer_ = new QTimer(this);
    axisTimer_->setInterval(30000);
    connect(axisTimer_, &QTimer::timeout, this, &ChartWidget::refreshAxes);

    // 串口信号
    connect(serial_, &QSerialPort::readyRead, this, &ChartWidget::onReadyRead);
    connect(serial_, &QSerialPort::errorOccurred, this, &ChartWidget::onError);

    // 折线图初始化
    chartView_ = new QChartView(this);
    chartView_->setRenderHint(QPainter::Antialiasing);

    chart_ = new QChart();

    // 温度线(红)
    seriesT_ = new QLineSeries(chart_);
    seriesT_->setName(QStringLiteral("温度"));
    seriesT_->setColor(QColor(255, 59, 48)); // 红
    chart_->addSeries(seriesT_);

    // 湿度线(蓝)
    seriesH_ = new QLineSeries(chart_);
    seriesH_->setName(QStringLiteral("湿度"));
    seriesH_->setColor(QColor(0, 122, 255)); // 蓝
    chart_->addSeries(seriesH_);

    // X 轴（时间）
    axisX_ = new QDateTimeAxis(chart_);
    axisX_->setFormat("mm:ss");
    axisX_->setTickCount(kXTicks);
    chart_->addAxis(axisX_, Qt::AlignBottom);
    seriesT_->attachAxis(axisX_);
    seriesH_->attachAxis(axisX_);

    // 左 Y 轴：温度(红)
    axisY_ = new QValueAxis(chart_);
    axisY_->setLabelFormat("%.1f");
    axisY_->setTitleText(QStringLiteral("温度℃"));
    axisY_->setLabelsBrush(QColor(255, 59, 48)); // 刻度红
    axisY_->setTitleBrush(QColor(255, 59, 48));  // 标题红
    chart_->addAxis(axisY_, Qt::AlignLeft);
    seriesT_->attachAxis(axisY_);

    // 右 Y 轴：湿度(蓝)
    axisY2_ = new QValueAxis(chart_);
    axisY2_->setLabelFormat("%.0f");
    axisY2_->setTitleText(QStringLiteral("湿度%RH"));
    axisY2_->setLabelsBrush(QColor(0, 122, 255)); // 刻度蓝
    axisY2_->setTitleBrush(QColor(0, 122, 255));  // 标题蓝
    axisY2_->setRange(0, 100);                    // %RH 常用范围
    chart_->addAxis(axisY2_, Qt::AlignRight);
    seriesH_->attachAxis(axisY2_);                // 湿度线挂右轴

    chartView_->setChart(chart_);


    setUiEnabled(false);      // 先禁用，等 openWith 成功后再启用

    alarmMgr_ = new AlarmManager(this);

    // 从 ini 读取阈值（和 SetUpWidget::saveToConfig 对应）
    QSettings s(QString::fromUtf8(CONFIG_INI_PATH), QSettings::IniFormat);

    AlarmThresholds th;
    th.tempNormal  = s.value("thresholds/temp_warn",   30).toDouble();
    th.tempSevere  = s.value("thresholds/temp_urgent", 35).toDouble();
    th.humiNormal  = s.value("thresholds/humi_warn",   65).toDouble();
    th.humiSevere  = s.value("thresholds/humi_urgent", 70).toDouble();
    th.lightNormal = s.value("thresholds/lux_warn",   200).toDouble();
    th.lightSevere = s.value("thresholds/lux_urgent", 100).toDouble();

    alarmMgr_->setThresholds(th);
}

ChartWidget::~ChartWidget() = default;

bool ChartWidget::openWith(const QString& comName)
{
    closePort(); // 幂等：先关再开
    const QString name = comName.trimmed();
    if (name.isEmpty()) {
        QMessageBox::critical(this, tr("打开失败"), tr("未选择有效串口"));
        setUiEnabled(false);
        return false;
    }
    serial_->setPortName(name);
    if (!serial_->open(QIODevice::ReadWrite)) {
        QMessageBox::critical(this, tr("打开失败"),
                              tr("无法打开 %1: %2").arg(name, serial_->errorString()));
        setUiEnabled(false);
        return false;
    }
    setUiEnabled(true);
    return true;
}

void ChartWidget::openPort() {
    QString name;
    if (comEdit_) {  // 如果 comEdit_ 非空
        name = comEdit_->text().trimmed();
    } else {
        name = QString();  // 空字符串
    }

    openWith(name.isEmpty() ? QString() : name);
}


void ChartWidget::closePort() {
    if (serial_->isOpen()) serial_->close();
    setUiEnabled(false);
}

// 发送命令
void ChartWidget::sendCommand(const QString &cmd) {
    if (!serial_->isOpen()) return;
    serial_->write(cmd.toUtf8());
    serial_->flush();
}
void ChartWidget::sendLedOn()  { sendCommand("LEDON"); }
void ChartWidget::sendLedOff() { sendCommand("LEDOFF"); }
void ChartWidget::sendFanOn()  { sendCommand("MOTORON"); }
void ChartWidget::sendFanOff() { sendCommand("MOTOROFF"); }

// 定时轮询
void ChartWidget::pollTemHumiLux() { sendCommand("TEMPHUMIPLS"); }

// 串口读取
void ChartWidget::onReadyRead() {
    rxBuffer_ += QString::fromUtf8(serial_->readAll());
    static const QRegularExpression re(R"(\r\n|\n|\r)");
    QStringList lines = rxBuffer_.split(re, QString::KeepEmptyParts);
    rxBuffer_ = lines.takeLast();
    for (const QString &raw : lines) parseOneLineStrict(raw.trimmed());
}

// 串口错误
void ChartWidget::onError(QSerialPort::SerialPortError err) {
    if (err != QSerialPort::NoError)
        qWarning("Serial error: %s", qPrintable(serial_->errorString()));
}

// 解析数据行
void ChartWidget::parseOneLineStrict(const QString &line) {
    static const QRegularExpression re(
        R"(Lux:\s*([+-]?\d+(?:\.\d+)?)\s*;\s*H:\s*([+-]?\d+(?:\.\d+)?)\s*;\s*T:\s*([+-]?\d+(?:\.\d+)?))"
    );
    auto m = re.match(line);
    if (!m.hasMatch()) return;

    const double lux  = m.captured(1).toDouble();
    const double hum  = m.captured(2).toDouble();
    const double temp = m.captured(3).toDouble();

    recordTemperature(temp);
    recordHumidity(hum);
    emit sensorUpdated(lux, hum, temp);

    const int lightInt = qRound(lux);

    // 先写 env_data，并拿到该行的 data_id（用于 alarm_info 外键）
    qint64 dataId = QtSQLop::insertEnvDataGetId(temp, hum, lightInt, /*deviceId*/1);
    if (dataId == 0) {
        qWarning("DB insert env_data failed: %s", qPrintable(QtSQLop::lastError()));
        return;
    }

    // 告警判定 + 入库 + 发信号到右侧告警栏/饼图
    alarmMgr_->checkAndPersist(dataId, temp, hum, lightInt);
}

// 记录点并调整轴
void ChartWidget::recordTemperature(double temp) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    seriesT_->append(now, temp);

    // 删除过旧数据
    const qint64 cutoff = now - kSpanMs;
    auto pts = seriesT_->pointsVector();
    int drop = 0;
    while (drop < pts.size() && pts[drop].x() < cutoff) ++drop;
    if (drop > 0) seriesT_->removePoints(0, drop);

    // 调整纵轴
    double minY = temp, maxY = temp;
    for (auto &p : seriesT_->pointsVector()) {
        minY = qMin(minY, p.y());
        maxY = qMax(maxY, p.y());
    }
    if (qFuzzyCompare(minY, maxY)) { minY -= 0.5; maxY += 0.5; }
    axisY_->setRange(minY, maxY);

    // 横轴固定时间窗口
    axisX_->setRange(QDateTime::fromMSecsSinceEpoch(now - kSpanMs),
                     QDateTime::fromMSecsSinceEpoch(now));
}

void ChartWidget::recordHumidity(double hum)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    seriesH_->append(now, hum);

    // 删除过旧数据（与温度同窗）
    const qint64 cutoff = now - kSpanMs;
    auto pts = seriesH_->pointsVector();
    int drop = 0;
    while (drop < pts.size() && pts[drop].x() < cutoff) ++drop;
    if (drop > 0) seriesH_->removePoints(0, drop);

    // 调整右侧湿度轴范围（给一点缓冲）
    double minY = hum, maxY = hum;
    for (const auto &p : seriesH_->pointsVector()) {
        minY = qMin(minY, p.y());
        maxY = qMax(maxY, p.y());
    }
    if (qFuzzyCompare(minY, maxY)) { minY -= 1.0; maxY += 1.0; }
    // 限制在 0~100 的常规区间内
    minY = qMax(0.0, floor(minY));
    maxY = qMin(100.0, ceil (maxY));
    axisY2_->setRange(minY, maxY);

    // 横轴时间窗与温度一致
    axisX_->setRange(QDateTime::fromMSecsSinceEpoch(now - kSpanMs),
                     QDateTime::fromMSecsSinceEpoch(now));
}


// 定时刷新横轴
void ChartWidget::refreshAxes() {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    axisX_->setRange(QDateTime::fromMSecsSinceEpoch(now - kSpanMs),
                     QDateTime::fromMSecsSinceEpoch(now));
}

// UI 启用/禁用
void ChartWidget::setUiEnabled(bool portOpen) {
    if (portOpen)
    {
        pollTimer_->start();
        axisTimer_->start();
        pollTemHumiLux();
    }
    else { pollTimer_->stop(); axisTimer_->stop(); }
}

// ===== 对外接口 =====
QChartView* ChartWidget::takeChartView() {
    if (!chartView_) return nullptr;
    if (auto *p = chartView_->parentWidget())
        if (auto *lay = p->layout()) lay->removeWidget(chartView_);
    chartView_->setParent(nullptr);
    return chartView_;
}

QWidget* ChartWidget::makeEnvStrip(QWidget* parent) {
    QWidget *w = new QWidget(parent);
    auto *v = new QVBoxLayout(w);
    QLabel *lblT = new QLabel("--", w);
    QLabel *lblH = new QLabel("--", w);
    QLabel *lblL = new QLabel("--", w);
    for (auto *lab : {lblT, lblH, lblL}) {
        QFont f = lab->font(); f.setBold(true); f.setPointSize(20);
        lab->setFont(f); lab->setStyleSheet("color:white;");
        lab->setAlignment(Qt::AlignCenter);
        v->addWidget(lab);
    }
    connect(this, &ChartWidget::sensorUpdated, w,
            [lblL,lblH,lblT](double L,double H,double T){
        lblT->setText(QString::number(T,'f',2));
        lblH->setText(QString::number(H,'f',2));
        lblL->setText(QString::number(L,'f',2));
    });
    return w;
}

QWidget* ChartWidget::makeMiniIoPanel(QWidget* parent) {
    QWidget *w = new QWidget(parent);
    auto *h = new QHBoxLayout(w);
    QLineEdit *ed = new QLineEdit("COM4", w);
    QPushButton *btnOpen=new QPushButton("打开串口",w);
    QPushButton *btnClose=new QPushButton("关闭串口",w);
    QPushButton *btnLedOn=new QPushButton("开灯",w);
    QPushButton *btnLedOff=new QPushButton("关灯",w);
    QPushButton *btnFanOn=new QPushButton("开风扇",w);
    QPushButton *btnFanOff=new QPushButton("关风扇",w);
    h->addWidget(new QLabel("端口：",w));
    h->addWidget(ed); h->addWidget(btnOpen); h->addWidget(btnClose);
    h->addWidget(btnLedOn); h->addWidget(btnLedOff);
    h->addWidget(btnFanOn); h->addWidget(btnFanOff); h->addStretch();
    connect(btnOpen,&QPushButton::clicked,this,[this,ed]{ comEdit_=ed; openPort(); });
    connect(btnClose,&QPushButton::clicked,this,&ChartWidget::closePort);
    connect(btnLedOn,&QPushButton::clicked,this,&ChartWidget::sendLedOn);
    connect(btnLedOff,&QPushButton::clicked,this,&ChartWidget::sendLedOff);
    connect(btnFanOn,&QPushButton::clicked,this,&ChartWidget::sendFanOn);
    connect(btnFanOff,&QPushButton::clicked,this,&ChartWidget::sendFanOff);
    return w;
}
