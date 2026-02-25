#include "AlarmManager.h"
#include <QDateTime>

AlarmManager::AlarmManager(QObject *p):QObject(p){ }

bool AlarmManager::checkAndPersist(qint64 dataId, double t, double h, int l)
{
    bool fired = false;
    const QDateTime now = QDateTime::currentDateTime();
    const QString   timeText = now.toString("yyyy-MM-dd HH:mm:ss");

    // 温度
    if (!isBad(t) && t >= th_.tempNormal) {
        auto level = (t >= th_.tempSevere) ? QtSQLop::AL_Severe : QtSQLop::AL_Normal;
        if (QtSQLop::insertAlarm(dataId, QtSQLop::AT_Temp, level, QString(), now)) {
            emit alarmRaised(QtSQLop::AT_Temp, level, timeText);
            fired = true;
        }
    }

    // 湿度
    if (!isBad(h) && h >= th_.humiNormal) {
        auto level = (h >= th_.humiSevere) ? QtSQLop::AL_Severe : QtSQLop::AL_Normal;
        if (QtSQLop::insertAlarm(dataId, QtSQLop::AT_Humi, level, QString(), now)) {
            emit alarmRaised(QtSQLop::AT_Humi, level, timeText);
            fired = true;
        }
    }

    // 光照
    if (l >= 0) {
        QtSQLop::AlarmLevel level;
        bool hit = false;
        if (l >= th_.lightNormal) { level = QtSQLop::AL_Normal; hit = true; }
        else if (l >= th_.lightSevere) { level = QtSQLop::AL_Severe; hit = true; }
        if (hit) {
            if (QtSQLop::insertAlarm(dataId, QtSQLop::AT_Light, level, QString(), now)) {
                emit alarmRaised(QtSQLop::AT_Light, level, timeText);
                fired = true;
            }
        }
    }

    return fired;
}
