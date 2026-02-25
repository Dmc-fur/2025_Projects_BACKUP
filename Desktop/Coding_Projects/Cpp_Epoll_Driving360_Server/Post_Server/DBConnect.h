#pragma once
#include <mysql/mysql.h>
#include <string>
#include <iostream>
using namespace std;

// 简单封装一条 MySQL 连接
class DBConnect
{
public:
    DBConnect();
    ~DBConnect();

    // 连接数据库，返回是否成功
    bool connectDB(const string& host,
        const string& user,
        const string& passwd,
        const string& dbname,
        unsigned int port);

    bool isConnected() const;

    // insert / update / delete
    bool execUpdate(const string& sql);

    // select 查询，结果通过 res 返回，调用者记得 mysql_free_result
    bool execQuery(const string& sql, MYSQL_RES*& res);

    void closeDB();

private:
    MYSQL m_conn;
    bool  m_connected;
};
