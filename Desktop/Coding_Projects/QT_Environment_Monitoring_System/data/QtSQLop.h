#ifndef QTSQL_OP_H
#define QTSQL_OP_H

#include <QDateTime>
#include <QString>
#include <QVector>
#include <QDate>
#include <functional>
#include <limits>
#include <bin/sqlite3.h>

struct DayHiLo {
    QDate  day;   // 自然日（yyyy-MM-dd）
    double tmax;  // 最高温；若当日无数据，用 NaN
    double tmin;  // 最低温；若当日无数据，用 NaN
};

class QtSQLop {
public:
    // 已经 DEFINES += DB_PATH=\\\"$${PWD}/bin/OMO250404.db\\\"，定义了标准路径
    static bool open(const QString &dbPath = QString::fromUtf8(DB_PATH));
    static void close();
    static QString lastError();

    // 近7日（含今天）每日最高/最低温；deviceId 缺省 1
    static bool queryLast7DaysHiLo(QVector<DayHiLo> &out, int deviceId = 1);

    /**
     * @brief 向 env_data 插入一条环境数据（时间戳使用本地时间 now）
     * @param temperature  温度(℃)
     * @param humidity     湿度(%RH)
     * @param light        光照(lux)
     * @param deviceId     设备ID，缺省1
     * @return true 成功，false 失败（用 lastError() 查看错误）
     */
    static bool insertEnvData(double temperature, double humidity, int light, int deviceId = 1);

    enum AlarmType { AT_Temp = 1, AT_Humi = 2, AT_Light = 3 };
    enum AlarmLevel { AL_Normal = 1, AL_Severe = 2 }; // 1=一般告警, 2=严重告警

    // 插入一条环境数据，返回自增 data_id（失败返回 0）
    static qint64 insertEnvDataGetId(double temperature, double humidity, int light, int deviceId = 1);

    // 写入告警记录（alarm_info）
    static bool insertAlarm(qint64 dataId, AlarmType type, AlarmLevel level,
                            const QString &desc = QString(), const QDateTime &when = QDateTime::currentDateTime());

    // 统计六类饼图用计数：温度/严重温度/湿度/严重湿度/光照/严重光照
    struct AlarmCounts {
        int tempNormal=0, tempSevere=0, humiNormal=0, humiSevere=0, lightNormal=0, lightSevere=0;
    };
    static bool queryAlarmCounts(AlarmCounts &out);

    struct AlarmRow {
        int alarm_type;   // 1温度 2湿度 3光照
        int alarm_level;  // 1一般 2严重
        QString alarm_time;
    };

    static bool queryAlarmsPage(QVector<AlarmRow>& out, int limit, int offset);
    static int  countAlarms();

    // === 用户表 user_info 相关 ===
    // 登录：账号 + MD5密码；成功可返回 user_id 与 nickname
    static bool loginUser(const QString &account, const QString &md5Pwd,
                          int *outUserId = nullptr, QString *outNickname = nullptr);

    // 账号是否已存在
    static bool usernameExists(const QString &account);

    // 注册：写入 account/nickname/md5Pwd，create_time=now，user_status=0
    static bool registerUser(const QString &account, const QString &nickname, const QString &md5Pwd);

    // 在线状态：登录成功置 1、登出置 0
    static bool setUserStatus(const QString &account, int status);

    static bool setUserlast_login_at(const QString &account);   //写入最后登陆时间（当前时间）


    // ================ 设备表 device_info 相关 ================
    struct DeviceRow {
        int     device_id;
        QString device_name;   // 原始名称
        int     device_type;   // 1=摄像头 2=视频
        QString access_time;   // "yyyy-MM-dd HH:mm:ss"
        int     device_status; // 0/1
    };
    static bool queryDevices(QVector<DeviceRow>& out);

    static bool insertVideoInfo(int device_id,
                                const QString& video_name,
                                const QString& video_path,   // 相对 bin
                                int duration_s,
                                const QString& record_start_time, // "YYYY-MM-DD hh:mm:ss"
                                const QString& record_end_time);


    // ================ 视频表 video_info 相关 ================
    struct VideoRow {
        int     video_id;
        int     device_id;
        QString video_name;
        QString video_path;        // 相对 bin 目录
        int     duration_s;
        QString record_start_time; // "YYYY-MM-DD HH:MM:SS"
        QString record_end_time;   // "YYYY-MM-DD HH:MM:SS"
    };

    // 倒序分页（page 从 1 开始；返回 out 与总条数 totalCount）
    static bool queryVideosPaged(QVector<VideoRow> &out,
                                 int page, int pageSize,
                                 int *totalCount = nullptr);

    // 按日期过滤 + 倒序分页（date 为自然日；例如 2025-09-19）
    static bool queryVideosByDatePaged(QVector<VideoRow> &out,
                                       const QDate &date,
                                       int page, int pageSize,
                                       int *totalCount = nullptr);
    static QString  s_lastErr;

private:
    static bool prepare(const char *sql, sqlite3_stmt **stmt);
    static bool execNonQuery(const char *sql,
                             const std::function<void(sqlite3_stmt*)> &binder = nullptr);
    static sqlite3 *s_db;
};

#endif // QTSQL_OP_H
