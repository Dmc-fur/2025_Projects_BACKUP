#include "DBConnect.h"
using namespace std;

DBConnect::DBConnect()
{
    m_connected = false;
    mysql_init(&m_conn);
}

DBConnect::~DBConnect()
{
    closeDB();
}

bool DBConnect::connectDB(const string& host,
    const string& user,
    const string& passwd,
    const string& dbname,
    unsigned int port)
{
    MYSQL* p = mysql_real_connect(&m_conn,
        host.c_str(),
        user.c_str(),
        passwd.c_str(),
        dbname.c_str(),
        port,
        NULL,
        0);
    if (p == NULL)
    {
        cout << "[DBConnect] 连接数据库失败: "
            << mysql_error(&m_conn) << endl;
        m_connected = false;
        return false;
    }

    // 设置字符集，避免中文乱码
    mysql_set_character_set(&m_conn, "utf8mb4");

    m_connected = true;
    cout << "[DBConnect] 数据库连接成功" << endl;
    return true;
}

bool DBConnect::isConnected() const
{
    return m_connected;
}

bool DBConnect::execUpdate(const string& sql)
{
    if (!m_connected)
    {
        cout << "[DBConnect] 尚未连接数据库，无法执行更新语句" << endl;
        return false;
    }

    int ret = mysql_query(&m_conn, sql.c_str());
    if (ret != 0)
    {
        cout << "[DBConnect] execUpdate 失败: "
            << mysql_error(&m_conn)
            << " SQL = " << sql << endl;
        return false;
    }

    return true;
}

bool DBConnect::execQuery(const string& sql, MYSQL_RES*& res)
{
    res = NULL;

    if (!m_connected)
    {
        cout << "[DBConnect] 尚未连接数据库，无法执行查询语句" << endl;
        return false;
    }

    int ret = mysql_query(&m_conn, sql.c_str());
    if (ret != 0)
    {
        cout << "[DBConnect] execQuery 失败: "
            << mysql_error(&m_conn)
            << " SQL = " << sql << endl;
        return false;
    }

    res = mysql_store_result(&m_conn);
    if (res == NULL)
    {
        // 对于没有结果集的语句，返回 NULL，调用方自己判断
        if (mysql_field_count(&m_conn) != 0)
        {
            cout << "[DBConnect] store_result 失败: "
                << mysql_error(&m_conn) << endl;
            return false;
        }
    }

    return true;
}

void DBConnect::closeDB()
{
    if (m_connected)
    {
        mysql_close(&m_conn);
        m_connected = false;
        cout << "[DBConnect] 关闭数据库连接" << endl;
    }
}
