#ifndef ALARMMANAGER_H
#define ALARMMANAGER_H
#include <QObject>
#include "QtSQLop.h"

struct AlarmThresholds {
    // 温度、湿度：一般 < 严重
    double tempNormal;   double tempSevere;
    double humiNormal;   double humiSevere;
    // 光照：一般 > 严重
    double lightNormal;  double lightSevere;
};

class AlarmManager : public QObject {
    Q_OBJECT
public:
    explicit AlarmManager(QObject* parent=nullptr);

    void setThresholds(const AlarmThresholds& t) { th_ = t; }
    AlarmThresholds thresholds() const { return th_; }

    // 传入一次测量（已成功写 env_data，拿到 data_id），按阈值落盘并返回是否触发至少一条
    bool checkAndPersist(qint64 dataId, double temp, double humi, int light);

signals:
    void alarmRaised(QtSQLop::AlarmType type, QtSQLop::AlarmLevel level,
                     QString timeText); // 用于右侧报警栏即时显示

private:
    AlarmThresholds th_;
    static bool isBad(double v) { return std::isnan(v) || std::isinf(v); }
};


#endif // ALARMMANAGER_H
