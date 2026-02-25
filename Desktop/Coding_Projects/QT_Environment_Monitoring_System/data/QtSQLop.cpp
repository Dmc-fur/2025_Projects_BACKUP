#include "QtSQLop.h"
#include <QFile>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>


// 静态成员
sqlite3* QtSQLop::s_db = nullptr;
QString  QtSQLop::s_lastErr;

bool QtSQLop::open(const QString &dbPath)
{
    if (s_db) return true;

    // 1) 解析绝对路径：相对路径一律相对可执行文件目录（bin）
    QString path = dbPath.isEmpty() ? QString::fromUtf8(DB_PATH) : dbPath;
    if (QDir::isRelativePath(path)) {
        path = QDir(QCoreApplication::applicationDirPath()).filePath(path);
    }

    // 2) 打开
    int rc = sqlite3_open(path.toUtf8().constData(), &s_db);
    if (rc != SQLITE_OK) {
        s_lastErr = QString("open %1 failed: %2").arg(path,
                     QString::fromUtf8(sqlite3_errmsg(s_db)));
        if (s_db) { sqlite3_close(s_db); s_db = nullptr; }
        return false;
    }

    // 3) 基础PRAGMA（可保留）
    execNonQuery("PRAGMA foreign_keys = ON;");
    execNonQuery("PRAGMA journal_mode = DELETE;");
    execNonQuery("PRAGMA synchronous = NORMAL;");

    return true;
}


void QtSQLop::close()
{
    if (s_db) {
        sqlite3_close(s_db);
        s_db = nullptr;
    }
}

QString QtSQLop::lastError()
{
    return s_lastErr;
}

bool QtSQLop::prepare(const char *sql, sqlite3_stmt **stmt)
{
    if (!s_db) {
        s_lastErr = "DB not opened";
        return false;
    }
    int rc = sqlite3_prepare_v2(s_db, sql, -1, stmt, nullptr);
    if (rc != SQLITE_OK) {
        s_lastErr = QString("prepare failed: %1")
                    .arg(QString::fromUtf8(sqlite3_errmsg(s_db)));
        return false;
    }
    return true;
}

bool QtSQLop::execNonQuery(const char *sql,
                           const std::function<void(sqlite3_stmt*)> &binder)
{
    sqlite3_stmt *st = nullptr;
    if (!prepare(sql, &st)) {
        return false;
    }

    if (binder) {
        binder(st);
    }

    int rc = sqlite3_step(st);
    if (rc != SQLITE_DONE) {
        s_lastErr = QString("exec failed: %1")
                    .arg(QString::fromUtf8(sqlite3_errmsg(s_db)));
        sqlite3_finalize(st);
        return false;
    }
    sqlite3_finalize(st);
    return true;
}


bool QtSQLop::insertEnvData(double temperature, double humidity, int light, int deviceId)
{
    // collect_time 使用 sqlite 本地时区时间戳，精度到秒
    static const char *SQL_INS =
        "INSERT INTO env_data (device_id, temperature, humidity, light_intensity, collect_time) "
        "VALUES (?1, ?2, ?3, ?4, datetime('now','localtime'));";

    return execNonQuery(SQL_INS, [&](sqlite3_stmt *st){
        sqlite3_bind_int   (st, 1, deviceId);
        sqlite3_bind_double(st, 2, temperature);
        sqlite3_bind_double(st, 3, humidity);
        sqlite3_bind_int   (st, 4, light);
    });
}



bool QtSQLop::queryLast7DaysHiLo(QVector<DayHiLo> &out, int deviceId)
{
    out.clear();
    if (!s_db) {
        s_lastErr = "DB not opened";
        return false;
    }

    // collect_time 为 "YYYY-MM-DD HH:MM:SS"
    // 用 substr(collect_time,1,10) 取出 YYYY-MM-DD
    static const char *SQL_ONE_DAY =
        "SELECT MAX(temperature) AS tmax, MIN(temperature) AS tmin "
        "FROM env_data "
        "WHERE device_id=?1 AND substr(collect_time,1,10)=?2;";

    sqlite3_stmt *st = nullptr;
    if (!prepare(SQL_ONE_DAY, &st)) {
        return false;
    }

    const QDate today = QDate::currentDate();

    // 从今天往前 6 天，总计 7 天
    for (int i = 6; i >= 0; --i) {
        const QDate day = today.addDays(-i);
        const QString dayStr = day.toString("yyyy-MM-dd");

        // 绑定参数
        sqlite3_reset(st);
        sqlite3_clear_bindings(st);
        sqlite3_bind_int (st, 1, deviceId);
        const QByteArray dayUtf8 = dayStr.toUtf8();
        sqlite3_bind_text(st, 2, dayUtf8.constData(), -1, SQLITE_TRANSIENT);

        int rc = sqlite3_step(st);
        if (rc == SQLITE_ROW) {
            DayHiLo row;
            row.day = day;

            if (sqlite3_column_type(st, 0) == SQLITE_NULL) {
                row.tmax = std::numeric_limits<double>::quiet_NaN();
            } else {
                row.tmax = sqlite3_column_double(st, 0);
            }

            if (sqlite3_column_type(st, 1) == SQLITE_NULL) {
                row.tmin = std::numeric_limits<double>::quiet_NaN();
            } else {
                row.tmin = sqlite3_column_double(st, 1);
            }

            out.push_back(row);
        } else if (rc == SQLITE_DONE) {
            // 理论上 SELECT 不会直接 DONE，这里兜底给一行空数据
            DayHiLo row;
            row.day  = day;
            row.tmax = std::numeric_limits<double>::quiet_NaN();
            row.tmin = std::numeric_limits<double>::quiet_NaN();
            out.push_back(row);
        } else {
            s_lastErr = QString::fromUtf8(sqlite3_errmsg(s_db));
            sqlite3_finalize(st);
            out.clear();
            return false;
        }
    }

    sqlite3_finalize(st);

    // 保险：确保一定是 7 行
    if (out.size() != 7) {
        out.clear();
        for (int i = 6; i >= 0; --i) {
            DayHiLo r;
            r.day  = today.addDays(-i);
            r.tmax = std::numeric_limits<double>::quiet_NaN();
            r.tmin = std::numeric_limits<double>::quiet_NaN();
            out.push_back(r);
        }
    }
    return true;
}


qint64 QtSQLop::insertEnvDataGetId(double temperature, double humidity, int light, int deviceId)
{
    static const char *SQL_INS =
        "INSERT INTO env_data (device_id, temperature, humidity, light_intensity, collect_time) "
        "VALUES (?1, ?2, ?3, ?4, datetime('now','localtime'));";
    if (!execNonQuery(SQL_INS, [&](sqlite3_stmt *st){
        sqlite3_bind_int   (st, 1, deviceId);
        sqlite3_bind_double(st, 2, temperature);
        sqlite3_bind_double(st, 3, humidity);
        sqlite3_bind_int   (st, 4, light);
    })) return 0;

    // 返回自增 id
    return (qint64)sqlite3_last_insert_rowid(s_db);
}

bool QtSQLop::insertAlarm(qint64 dataId, AlarmType type, AlarmLevel level,
                          const QString &desc, const QDateTime &when)
{
    static const char *SQL_AL =
        "INSERT INTO alarm_info (data_id, alarm_type, alarm_level, alarm_time, alarm_desc) "
        "VALUES (?1, ?2, ?3, ?4, ?5);";
    const QByteArray t = when.toString("yyyy-MM-dd HH:mm:ss").toUtf8();
    return execNonQuery(SQL_AL, [&](sqlite3_stmt *st){
        sqlite3_bind_int  (st, 1, (int)dataId);
        sqlite3_bind_int  (st, 2, (int)type);
        sqlite3_bind_int  (st, 3, (int)level);
        sqlite3_bind_text (st, 4, t.constData(), -1, SQLITE_TRANSIENT);
        if (desc.isEmpty()) sqlite3_bind_null(st, 5);
        else {
            const QByteArray d = desc.toUtf8();
            sqlite3_bind_text(st, 5, d.constData(), -1, SQLITE_TRANSIENT);
        }
    });
}

bool QtSQLop::queryAlarmCounts(AlarmCounts &out)
{
    memset(&out, 0, sizeof(out));
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    // 统计每种 (type, level) 的数量
    static const char *SQL =
        "SELECT alarm_type, alarm_level, COUNT(*) "
        "FROM alarm_info GROUP BY alarm_type, alarm_level;";

    sqlite3_stmt *st = nullptr;
    if (!prepare(SQL, &st)) return false;

    while (true) {
        int rc = sqlite3_step(st);
        if (rc == SQLITE_ROW) {
            int type  = sqlite3_column_int(st, 0);
            int level = sqlite3_column_int(st, 1);
            int cnt   = sqlite3_column_int(st, 2);

            if (type == AT_Temp  && level == AL_Normal) out.tempNormal  = cnt;
            if (type == AT_Temp  && level == AL_Severe) out.tempSevere  = cnt;
            if (type == AT_Humi  && level == AL_Normal) out.humiNormal  = cnt;
            if (type == AT_Humi  && level == AL_Severe) out.humiSevere  = cnt;
            if (type == AT_Light && level == AL_Normal) out.lightNormal = cnt;
            if (type == AT_Light && level == AL_Severe) out.lightSevere = cnt;
        } else if (rc == SQLITE_DONE) break;
        else { s_lastErr = QString::fromUtf8(sqlite3_errmsg(s_db)); sqlite3_finalize(st); return false; }
    }
    sqlite3_finalize(st);
    return true;
}

// data/QtSQLop.cpp 里追加实现
bool QtSQLop::queryAlarmsPage(QVector<AlarmRow>& out, int limit, int offset)
{
    out.clear();
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    static const char *SQL =
        "SELECT alarm_type, alarm_level, alarm_time "
        "FROM alarm_info "
        "ORDER BY alarm_time DESC "
        "LIMIT ?1 OFFSET ?2;";

    sqlite3_stmt *st = nullptr;
    if (!prepare(SQL, &st)) return false;

    sqlite3_bind_int(st, 1, qMax(0, limit));
    sqlite3_bind_int(st, 2, qMax(0, offset));

    while (true) {
        int rc = sqlite3_step(st);
        if (rc == SQLITE_ROW) {
            AlarmRow r;
            r.alarm_type  = sqlite3_column_int(st, 0);
            r.alarm_level = sqlite3_column_int(st, 1);
            r.alarm_time  = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st, 2)));
            out.push_back(r);
        } else if (rc == SQLITE_DONE) {
            break;
        } else {
            s_lastErr = QString::fromUtf8(sqlite3_errmsg(s_db));
            sqlite3_finalize(st);
            out.clear();
            return false;
        }
    }
    sqlite3_finalize(st);
    return true;
}

int QtSQLop::countAlarms()
{
    if (!s_db) { s_lastErr = "DB not opened"; return 0; }
    static const char *SQL = "SELECT COUNT(*) FROM alarm_info;";
    sqlite3_stmt *st = nullptr;
    if (!prepare(SQL, &st)) return 0;
    int total = 0;
    if (sqlite3_step(st) == SQLITE_ROW) {
        total = sqlite3_column_int(st, 0);
    }
    sqlite3_finalize(st);
    return total;
}

// ================ 用户表 user_info 相关 ================
bool QtSQLop::loginUser(const QString &account, const QString &md5Pwd,
                        int *outUserId, QString *outNickname)
{
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    static const char *SQL =
        "SELECT user_id, user_nickname "
        "FROM user_info "
        "WHERE user_account=?1 AND user_password=?2 "
        "LIMIT 1;";

    sqlite3_stmt *st = nullptr;
    if (!prepare(SQL, &st)) return false;

    const QByteArray a = account.toUtf8();
    const QByteArray p = md5Pwd.toUtf8();
    sqlite3_bind_text(st, 1, a.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, p.constData(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        if (outUserId)    *outUserId    = sqlite3_column_int(st, 0);
        if (outNickname)  *outNickname  = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st, 1)));
        sqlite3_finalize(st);
        return true;
    } else if (rc == SQLITE_DONE) {
        sqlite3_finalize(st);
        return false;
    } else {
        s_lastErr = QString::fromUtf8(sqlite3_errmsg(s_db));
        sqlite3_finalize(st);
        return false;
    }
}

bool QtSQLop::usernameExists(const QString &account)
{
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    static const char *SQL =
        "SELECT 1 FROM user_info WHERE user_account=?1 LIMIT 1;";

    sqlite3_stmt *st = nullptr;
    if (!prepare(SQL, &st)) return false;

    const QByteArray a = account.toUtf8();
    sqlite3_bind_text(st, 1, a.constData(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(st);
    bool exists = (rc == SQLITE_ROW);
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) {
        s_lastErr = QString::fromUtf8(sqlite3_errmsg(s_db));
    }
    sqlite3_finalize(st);
    return exists;
}

bool QtSQLop::setUserlast_login_at(const QString &account)
{
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    // 使用本地时间；若希望存UTC，可改为 datetime('now')
    static const char *SQL =
        "UPDATE user_info "
        "SET last_login_at = datetime('now','localtime') "
        "WHERE user_account = ?1;";

    return execNonQuery(SQL, [&](sqlite3_stmt *st){
        sqlite3_bind_text(st, 1, account.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    });
}


bool QtSQLop::registerUser(const QString &account, const QString &nickname, const QString &md5Pwd)
{
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    // 账号查重
    if (usernameExists(account)) {
        s_lastErr = "account exists";
        return false;
    }

    static const char *SQL =
        "INSERT INTO user_info (user_account, user_nickname, user_password, create_time, user_status) "
        "VALUES (?1, ?2, ?3, datetime('now','localtime'), 0);";

    return execNonQuery(SQL, [&](sqlite3_stmt *st){
        const QByteArray a = account.toUtf8();
        const QByteArray n = nickname.toUtf8();
        const QByteArray p = md5Pwd.toUtf8();
        sqlite3_bind_text(st, 1, a.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 2, n.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 3, p.constData(), -1, SQLITE_TRANSIENT);
    });
}

bool QtSQLop::setUserStatus(const QString &account, int status)
{
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    const char *SQL = nullptr;

    if (status == 1) {
        // 用户上线时，同时更新最近登录时间（使用本地时间）
        SQL = "UPDATE user_info "
              "SET user_status=?1, last_login_at=datetime('now','localtime') "
              "WHERE user_account=?2;";
    } else {
        // 用户下线时，仅更新状态
        SQL = "UPDATE user_info "
              "SET user_status=?1 "
              "WHERE user_account=?2;";
    }

    return execNonQuery(SQL, [&](sqlite3_stmt *st){
        const QByteArray a = account.toUtf8();
        sqlite3_bind_int(st, 1, status);
        sqlite3_bind_text(st, 2, a.constData(), -1, SQLITE_TRANSIENT);
    });
}


bool QtSQLop::queryDevices(QVector<DeviceRow>& out)
{
    out.clear();
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    static const char *SQL =
        "SELECT device_id, device_name, device_type, access_time, device_status "
        "FROM device_info "
        "ORDER BY device_id ASC;";

    sqlite3_stmt *st = nullptr;
    if (!prepare(SQL, &st)) return false;

    while (true) {
        int rc = sqlite3_step(st);
        if (rc == SQLITE_ROW) {
            DeviceRow r;
            r.device_id     = sqlite3_column_int(st, 0);
            r.device_name   = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st, 1)));
            r.device_type   = sqlite3_column_int(st, 2);
            r.access_time   = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st, 3)));
            r.device_status = sqlite3_column_int(st, 4);
            out.push_back(r);
        } else if (rc == SQLITE_DONE) {
            break;
        } else {
            s_lastErr = QString::fromUtf8(sqlite3_errmsg(s_db));
            sqlite3_finalize(st);
            out.clear();
            return false;
        }
    }
    sqlite3_finalize(st);
    return true;
}


bool QtSQLop::insertVideoInfo(int device_id,
                              const QString& video_name,
                              const QString& video_path,
                              int duration_s,
                              const QString& record_start_time,
                              const QString& record_end_time)
{
    if (!open()) { s_lastErr = "DB not opened"; return false; }

    static const char *SQL =
        "INSERT INTO video_info (device_id, video_name, video_path, duration_s, record_start_time, record_end_time) "
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6);";

    return execNonQuery(SQL, [&](sqlite3_stmt *st){
        const QByteArray vname = video_name.toUtf8();
        const QByteArray vpath = video_path.toUtf8();
        const QByteArray stime = record_start_time.toUtf8();
        const QByteArray etime = record_end_time.toUtf8();

        sqlite3_bind_int(st, 1, device_id);
        sqlite3_bind_text(st, 2, vname.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 3, vpath.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(st, 4, duration_s);
        sqlite3_bind_text(st, 5, stime.constData(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 6, etime.constData(), -1, SQLITE_TRANSIENT);
    });
}





// ---------------- video_info：分页/倒序 查询 ----------------
static bool _queryVideoCount(sqlite3 *db, int &count, const char *whereSql = nullptr, const QByteArray &dateStr = QByteArray())
{
    count = 0;
    if (!db) return false;

    const char *SQL_ALL = "SELECT COUNT(*) FROM video_info;";
    const char *SQL_BYD = "SELECT COUNT(*) FROM video_info WHERE substr(record_start_time,1,10)=?1;";

    const char *SQL = whereSql ? SQL_BYD : SQL_ALL;

    sqlite3_stmt *st = nullptr;
    if (sqlite3_prepare_v2(db, SQL, -1, &st, nullptr) != SQLITE_OK) {
        QtSQLop::s_lastErr = QString::fromUtf8(sqlite3_errmsg(db));
        return false;
    }

    if (whereSql) {
        sqlite3_bind_text(st, 1, dateStr.constData(), -1, SQLITE_TRANSIENT);
    }

    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        count = sqlite3_column_int(st, 0);
        sqlite3_finalize(st);
        return true;
    } else {
        QtSQLop::s_lastErr = QString::fromUtf8(sqlite3_errmsg(db));
        sqlite3_finalize(st);
        return false;
    }
}

static bool _fillVideoRows(sqlite3 *db, QVector<QtSQLop::VideoRow> &out,
                           int page, int pageSize,
                           const char *whereSql = nullptr, const QByteArray &dateStr = QByteArray())
{
    out.clear();
    if (!db) return false;

    const char *SQL_ALL =
        "SELECT video_id, device_id, video_name, video_path, duration_s, "
        "       record_start_time, record_end_time "
        "FROM video_info "
        "ORDER BY video_id DESC "
        "LIMIT ?1 OFFSET ?2;";

    const char *SQL_BYD =
        "SELECT video_id, device_id, video_name, video_path, duration_s, "
        "       record_start_time, record_end_time "
        "FROM video_info "
        "WHERE substr(record_start_time,1,10)=?1 "
        "ORDER BY video_id DESC "
        "LIMIT ?2 OFFSET ?3;";

    const char *SQL = whereSql ? SQL_BYD : SQL_ALL;

    sqlite3_stmt *st = nullptr;
    if (sqlite3_prepare_v2(db, SQL, -1, &st, nullptr) != SQLITE_OK) {
        QtSQLop::s_lastErr = QString::fromUtf8(sqlite3_errmsg(db));
        return false;
    }

    const int limit  = pageSize > 0 ? pageSize : 10;
    const int offset = (page > 0 ? (page - 1) : 0) * limit;

    int bindIdx = 1;
    if (whereSql) {
        sqlite3_bind_text(st, bindIdx++, dateStr.constData(), -1, SQLITE_TRANSIENT);
    }
    sqlite3_bind_int(st, bindIdx++, limit);
    sqlite3_bind_int(st, bindIdx++, offset);

    int rc = SQLITE_ROW;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        QtSQLop::VideoRow r;
        r.video_id           = sqlite3_column_int(st, 0);
        r.device_id          = sqlite3_column_int(st, 1);
        r.video_name         = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st,2)));
        r.video_path         = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st,3)));
        r.duration_s         = sqlite3_column_int(st, 4);
        r.record_start_time  = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st,5)));
        r.record_end_time    = QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(st,6)));
        out.push_back(r);
    }

    if (rc != SQLITE_DONE) {
        QtSQLop::s_lastErr = QString::fromUtf8(sqlite3_errmsg(db));
        sqlite3_finalize(st);
        out.clear();
        return false;
    }
    sqlite3_finalize(st);
    return true;
}

bool QtSQLop::queryVideosPaged(QVector<VideoRow> &out, int page, int pageSize, int *totalCount)
{
    if (!s_db) { s_lastErr = "DB not opened"; return false; }

    int cnt = 0;
    if (!_queryVideoCount(s_db, cnt, nullptr, QByteArray())) return false;
    if (totalCount) *totalCount = cnt;

    return _fillVideoRows(s_db, out, page, pageSize, nullptr, QByteArray());
}

bool QtSQLop::queryVideosByDatePaged(QVector<VideoRow> &out, const QDate &date, int page, int pageSize, int *totalCount)
{
    if (!s_db) { s_lastErr = "DB not opened"; return false; }
    if (!date.isValid())   { s_lastErr = "invalid date"; return false; }

    const QByteArray d = date.toString("yyyy-MM-dd").toUtf8();

    int cnt = 0;
    const char *WHERE = "substr(record_start_time,1,10)=?1";
    if (!_queryVideoCount(s_db, cnt, WHERE, d)) return false;
    if (totalCount) *totalCount = cnt;

    return _fillVideoRows(s_db, out, page, pageSize, WHERE, d);
}

