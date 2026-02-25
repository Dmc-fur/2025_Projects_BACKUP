#ifndef SETUPWIDGET_H
#define SETUPWIDGET_H

#include <QWidget>
#include <QMap>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
#include <QtSerialPort/QSerialPortInfo>
#include <QtSerialPort/QSerialPort>



class QLabel;
class QLineEdit;
class QPushButton;
class QComboBox;
class QDoubleSpinBox;
class QHBoxLayout;
class QVBoxLayout;
class QGroupBox;

struct RecordingSettings {
    QString videoDir;      // 视频存储目录
    int     intervalSec;   // 采集间隔：30/60/120
    int     cameraIndex;   // 摄像头索引（从 0 开始）
    double  tempWarn, tempUrgent;
    double  humiWarn, humiUrgent;
    double  luxWarn,  luxUrgent;
    QString comName;    //串口参数和波特率
    int     baud = 115200;
};

// 轻量的验证结果（errors 为空即视为通过）
struct ValidationResult {
    bool ok = false;
    QMap<QString, QString> errors;  // key: 字段名, value: 错误信息
};

// 设置界面（首次进入必配；已配置则回填）
class SetUpWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SetUpWidget(QWidget *parent = nullptr);

signals:
    // 设置完成并校验通过后发出 —— 外部收到后跳转主界面并启动录像
    void settingsAccepted(const RecordingSettings& s);

public slots:
    // 外部可调用：读取已有配置并回填到控件
    void loadFromConfig();
    // 外部可调用：清空，创建ini并填默认值（首次运行），其中录制的视频默认保存在项目内的目录
    void loadDefaults();

private slots:
    // 交互槽
    void onBrowseVideoDir();       // 选择视频存储目录（只允许目录）
    void onRefreshCameras();       // 枚举摄像头列表
    void onConfirmClicked();       // “确定”按钮：确认→校验→保存→emit settingsAccepted
    void onCancelClicked();        // “取消”按钮：关闭或返回上页

private:
    // UI 构建
    void initUI();                 // 构造控件与布局、设置范围/精度/占位符等
    void initQss();                // 加载 index.qss 统一样式
    void buildVideoGroup();        // “视频设置”分组：目录/浏览、采集间隔
    void buildCameraGroup();       // “摄像头设置”分组：设备选择、刷新
    void buildThresholdGroup();    // “阈值设置”分组：温/湿/光 warn/urgent
    void buildCOMGroup();          // 底部左侧，选择COM口
    void buildButtons();           // 底部 确定/取消

    // 数据流
    RecordingSettings collectFromUI() const;       // 把控件值收集成结构体
    void fillToUI(const RecordingSettings& s);     // 用结构体值回填到控件
    ValidationResult validate(const RecordingSettings& s) const;  // 合法性校验
    bool saveToConfig(const RecordingSettings& s); // 写 QSettings（INI）

    // COM口相关
    QGroupBox   *comGroup      = nullptr;
    QComboBox   *comboCom      = nullptr;
    QComboBox   *comboBaud     = nullptr;
    QPushButton *btnRefreshCom = nullptr;


    // 校验子函数 ，每个部件的校验函数独立编写
    bool isDirWritable(const QString& dir, QString* why) const;   // 目录
    bool isCameraUsable(int index, QString* why) const;           // 摄像头（只校验索引是否存在）
    bool isThresholdsValid(const RecordingSettings& s, QString* why) const;
    bool isComUsableQuick(const QString& name, int baud, QString* why) const; //  COM

    // 顶层布局
    QVBoxLayout *rootLay = nullptr;

    // 分组：视频设置
    QGroupBox   *videoGroup = nullptr;
    QLineEdit   *editVideoDir = nullptr;   // 只读，展示选择的目录
    QPushButton *btnBrowseDir = nullptr;
    QComboBox   *comboInterval = nullptr;  // {30秒, 1分钟, 2分钟}

    // 分组：摄像头
    QGroupBox   *cameraGroup = nullptr;
    QComboBox   *comboCamera = nullptr;    // 摄像头枚举（索引 + 名称）
    QPushButton *btnRefreshCam = nullptr;

    // 分组：阈值
    QGroupBox      *thGroup = nullptr;
    QDoubleSpinBox *spinTempWarn = nullptr;
    QDoubleSpinBox *spinTempUrg  = nullptr;
    QDoubleSpinBox *spinHumiWarn = nullptr;
    QDoubleSpinBox *spinHumiUrg  = nullptr;
    QDoubleSpinBox *spinLuxWarn  = nullptr;
    QDoubleSpinBox *spinLuxUrg   = nullptr;

    // 底部按钮
    QWidget     *btnBar      = nullptr;
    QPushButton *btnOk       = nullptr;
    QPushButton *btnCancel   = nullptr;


protected:
    void paintEvent(QPaintEvent *event) override;
};

#endif // SETUPWIDGET_H
