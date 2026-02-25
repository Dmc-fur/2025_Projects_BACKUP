#ifndef CHARTWIDGET_H
#define CHARTWIDGET_H

#include <QMainWindow>
#include <QtSerialPort/QSerialPort>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>
#include <QLineEdit>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QLabel>
#include <QTimer>
#include <QRegularExpression>
#include "data/AlarmManager.h"

QT_CHARTS_USE_NAMESPACE

/**
 * @brief ChartWidget
 * - 串口通信：打开/关闭/收发指令
 * - 控制命令：开关灯、开关风扇
 * - 数据解析：解析 Lux/H/T 格式数据
 * - 图表显示：折线图显示温度
 * - 对外接口：数值更新信号、可提取的子控件
 */
class ChartWidget : public QMainWindow
{
    Q_OBJECT
public:
    explicit ChartWidget(QWidget *parent = nullptr);
    ~ChartWidget();
    QChartView* takeChartView();                       // 提取折线图视图
    QWidget* makeEnvStrip(QWidget* parent = nullptr);  // 生成环境数值条
    QWidget* makeMiniIoPanel(QWidget* parent = nullptr); // 生成设备控制面板
    bool openWith(const QString& comName);  //按需打开指定串口（设置页完成后调用）

signals:
    void sensorUpdated(double lux, double hum, double temp);  // 新数据信号

private slots:
    void openPort();
    void closePort();
    void sendLedOn();
    void sendLedOff();
    void sendFanOn();
    void sendFanOff();
    void pollTemHumiLux();
    void onReadyRead();
    void onError(QSerialPort::SerialPortError err);
    void refreshAxes();

private:
    void setUiEnabled(bool portOpen);
    void sendCommand(const QString &cmd);
    void parseOneLineStrict(const QString &line);
    void recordTemperature(double temp);
    void recordHumidity(double hum);

private:
    // 串口
    QSerialPort *serial_{nullptr};
    QString rxBuffer_;
    QLineEdit *comEdit_{nullptr};
    AlarmManager *alarmMgr_{nullptr};

    // 控制按钮
    QPushButton *openBtn_{nullptr};
    QPushButton *closeBtn_{nullptr};
    QPushButton *ledOnBtn_{nullptr};
    QPushButton *ledOffBtn_{nullptr};
    QPushButton *fanOnBtn_{nullptr};
    QPushButton *fanOffBtn_{nullptr};

    // 状态与日志
    QLabel *statusLbl_{nullptr};
    QPlainTextEdit *logEdit_{nullptr};
    QLabel *luxLbl_{nullptr};
    QLabel *humLbl_{nullptr};
    QLabel *tempLbl_{nullptr};

    // 图表
    QChartView *chartView_{nullptr};
    QChart *chart_{nullptr};
    QLineSeries *seriesT_{nullptr};
    QLineSeries *seriesH_{nullptr};
    QDateTimeAxis *axisX_{nullptr};
    QValueAxis *axisY_{nullptr};
    QValueAxis *axisY2_{nullptr};

    // 定时器
    QTimer *pollTimer_{nullptr};
    QTimer *axisTimer_{nullptr};

    // 常量
    const int kGridMs = 30000;   // 每格 30s
    const int kSpanMs = 180000;  // 显示 180s 窗口
    const int kXTicks = 6;      // 6 条刻度线
};

#endif // CHARTWIDGET_H
