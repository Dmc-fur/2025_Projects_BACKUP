// OperationLogOp.cpp
#include "OperationLogOp.h"

#include <mysql/mysql.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <fstream>
#include <iostream>
#include <string.h>

using namespace std;

// 静态成员定义
const int   OperationLogOp::EXPORT_INTERVAL_SEC = 300;  // 5 分钟
const char* OperationLogOp::EXPORT_DIR = "./log_export";
const char* OperationLogOp::LAST_ID_FILE = "./log_export/last_export_id.txt";

OperationLogOp::OperationLogOp(DBConnect* db)
{
    this->m_db = db;
    this->m_lastExportTime = time(NULL);
    this->m_lastExportedId = 0;

    this->loadLastExportedId();
}

void OperationLogOp::writeLog(const string& account,
    int operationType,
    const string& desc,
    int result)
{
    if (this->m_db == NULL || !this->m_db->isConnected())
    {
        // 数据库都没连上，写日志也没意义，直接返回
        return;
    }

    // 获取当前时间
    time_t now = time(NULL);
    struct tm* ptm = localtime(&now);
    char timeBuf[32] = { 0 };
    if (ptm != NULL)
    {
        strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", ptm);
    }

    // desc 里没有单引号，所以没有做单引号转义
    char sql[1024] = { 0 };
    snprintf(sql, sizeof(sql),
        "INSERT INTO operation_log "
        "(account, operation_type, operation_desc, operation_time, operation_result) "
        "VALUES('%s', %d, '%s', '%s', %d)",
        account.c_str(),
        operationType,
        desc.c_str(),
        timeBuf,
        result);

    bool ok = this->m_db->execUpdate(sql);
    if (!ok)
    {
        cout << "[OperationLogOp] 写入 operation_log 失败: " << sql << endl;
    }
}

void OperationLogOp::tryExportLogs()
{
    time_t now = time(NULL);
    if (now - this->m_lastExportTime < EXPORT_INTERVAL_SEC)
    {
        // 没到 5 分钟，不导出
        return;
    }

    this->m_lastExportTime = now;
    this->doExport();
}

void OperationLogOp::loadLastExportedId()
{
    // 先确保导出目录存在
    int ret = mkdir(EXPORT_DIR, 0755);
    if (ret != 0 && errno != EEXIST)
    {
        cout << "[OperationLogOp] 创建日志导出目录失败: " << EXPORT_DIR << endl;
    }

    ifstream in(LAST_ID_FILE);
    if (!in.is_open())
    {
        // 第一次运行，没有这个文件，认为从 0 开始
        this->m_lastExportedId = 0;
        return;
    }

    int id = 0;
    in >> id;
    if (!in.fail())
    {
        this->m_lastExportedId = id;
    }
    else
    {
        this->m_lastExportedId = 0;
    }
    in.close();
}

void OperationLogOp::saveLastExportedId()
{
    ofstream out(LAST_ID_FILE, ios::trunc);
    if (!out.is_open())
    {
        cout << "[OperationLogOp] 写入 last_export_id.txt 失败" << endl;
        return;
    }

    out << this->m_lastExportedId;
    out.close();
}

void OperationLogOp::doExport()
{
    if (this->m_db == NULL || !this->m_db->isConnected())
    {
        return;
    }

    char sql[512] = { 0 };
    snprintf(sql, sizeof(sql),
        "SELECT log_id, account, operation_type, operation_desc, "
        "DATE_FORMAT(operation_time,'%%Y-%%m-%%d %%H:%%i:%%s') AS op_time, "
        "operation_result "
        "FROM operation_log "
        "WHERE log_id > %d "
        "ORDER BY log_id",
        this->m_lastExportedId);

    MYSQL_RES* res = NULL;
    bool ok = this->m_db->execQuery(sql, res);
    if (!ok || res == NULL)
    {
        return;
    }

    my_ulonglong rowCount = mysql_num_rows(res);
    if (rowCount == 0)
    {
        mysql_free_result(res);
        return;
    }

    // 生成导出文件名：log_export/log_YYYYMMDD_HHMMSS.csv
    time_t now = time(NULL);
    struct tm* ptm = localtime(&now);
    char filename[256] = { 0 };
    if (ptm != NULL)
    {
        strftime(filename, sizeof(filename),
            "./log_export/log_%Y%m%d_%H%M%S.csv", ptm);
    }
    else
    {
        snprintf(filename, sizeof(filename),
            "./log_export/log_%ld.csv", (long)now);
    }

    ofstream out(filename, ios::out);
    if (!out.is_open())
    {
        cout << "[OperationLogOp] 打开导出文件失败: " << filename << endl;
        mysql_free_result(res);
        return;
    }

    // 表头（你说的“第一行写上该列对应的元素是什么”）
    out << "日志ID,用户账号,操作类型,操作描述,操作时间,操作结果" << endl;

    MYSQL_ROW row;
    int lastId = this->m_lastExportedId;

    while ((row = mysql_fetch_row(res)) != NULL)
    {
        // row[0]: log_id
        // row[1]: account
        // row[2]: operation_type
        // row[3]: operation_desc
        // row[4]: operation_time(格式化后的)
        // row[5]: operation_result

        int logId = 0;
        if (row[0] != NULL)
        {
            logId = atoi(row[0]);
        }

        string account;
        if (row[1] != NULL)
        {
            account = row[1];
        }

        int opType = 0;
        if (row[2] != NULL)
        {
            opType = atoi(row[2]);
        }

        // 把操作类型转成人更容易看懂的形式
        string opTypeText;
        if (opType == 1)
        {
            opTypeText = "1-登录";
        }
        else if (opType == 2)
        {
            opTypeText = "2-注册";
        }
        else if (opType == 3)
        {
            opTypeText = "3-上传视频/图片";
        }
        else if (opType == 4)
        {
            opTypeText = "4-视频播放记录";
        }
        else if (opType == 5)
        {
            opTypeText = "5-视频列表查询";
        }
        else if (opType == 6)
        {
            opTypeText = "6-图片列表查询";
        }
        else
        {
            if (row[2] != NULL)
            {
                opTypeText = row[2];
            }
            else
            {
                opTypeText = "0";
            }
        }

        string desc;
        if (row[3] != NULL)
        {
            desc = row[3];
        }

        string opTime;
        if (row[4] != NULL)
        {
            opTime = row[4];
        }

        int result = 0;
        if (row[5] != NULL)
        {
            result = atoi(row[5]);
        }

        string resultText;
        if (result == 1)
        {
            resultText = "成功";
        }
        else
        {
            resultText = "失败";
        }

        // 简单 CSV：用逗号分隔
        out << logId << ","
            << account << ","
            << opTypeText << ","
            << desc << ","
            << opTime << ","
            << resultText << endl;

        if (logId > lastId)
        {
            lastId = logId;
        }
    }

    out.close();
    mysql_free_result(res);

    // 更新“最后导出 ID”
    if (lastId > this->m_lastExportedId)
    {
        this->m_lastExportedId = lastId;
        this->saveLastExportedId();
    }

    cout << "[OperationLogOp] 已导出 " << rowCount
        << " 条日志到文件: " << filename << endl;
}
