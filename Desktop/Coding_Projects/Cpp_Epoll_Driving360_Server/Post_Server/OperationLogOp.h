// OperationLogOp.h
#pragma once

#include "DBConnect.h"
#include <string>
#include <time.h>

// 专门负责 operation_log 表的增、查和定时导出
class OperationLogOp
{
public:
    OperationLogOp(DBConnect* db);

    // 写一条通用日志
    // account        : 操作用户账号（可以为空字符串，表示系统级操作）
    // operationType  : 操作类型(1登录,2注册,3上传视频/图片,4播放记录,5视频列表查询,6图片列表查询等)
    // desc           : 操作描述，比如 "login ok" / "register fail: account exists"
    // result         : 操作结果(1成功,0失败)
    void writeLog(const string& account,
        int operationType,
        const string& desc,
        int result);

    // 每次在主循环里调用一次，由内部判断是否到导出时间（5分钟）
    void tryExportLogs();

private:
    DBConnect* m_db;          // 复用你已有的数据库连接
    time_t     m_lastExportTime;   // 上一次导出时间
    int        m_lastExportedId;   // 已导出的最后一个 log_id

    // 常量：导出间隔（秒），5 分钟
    static const int   EXPORT_INTERVAL_SEC;
    // 常量：日志导出目录
    static const char* EXPORT_DIR;
    // 常量：记录“最后导出 ID”的文件
    static const char* LAST_ID_FILE;

    void loadLastExportedId(); // 从文件中读取 m_lastExportedId
    void saveLastExportedId(); // 导出完成后更新文件
    void doExport();           // 真正执行一次导出
};
