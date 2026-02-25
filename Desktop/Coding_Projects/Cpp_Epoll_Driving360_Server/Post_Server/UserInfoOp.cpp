#include "UserInfoOp.h"
#include <string.h>
using namespace std;

UserInfoOp::UserInfoOp(DBConnect* db)
{
    m_db = db;
}

void UserInfoOp::checkLogin(const login& req, RESUSER& res)
{
    memset(&res, 0, sizeof(res));

    if (m_db == NULL || !m_db->isConnected())
    {
        res.type = 4; // 网络 / 数据库错误
        strcpy(res.msg, "db not connected");
        return;
    }

    // account 字段是 6-8 位账号，表里限制好了，所以这里简单拼接 SQL
    char sql[256];

    // 先看账号在不在
    memset(sql, 0, sizeof(sql));
    snprintf(sql,
        sizeof(sql),
        "SELECT passwd_md5, nickname FROM user_info "
        "WHERE account = '%s' LIMIT 1",
        req.account);

    MYSQL_RES* result = NULL;
    bool ok = m_db->execQuery(sql, result);
    if (!ok)
    {
        res.type = 4;
        strcpy(res.msg, "db query error");
        return;
    }

    MYSQL_ROW row = NULL;
    if (result != NULL)
    {
        row = mysql_fetch_row(result);
    }

    if (row == NULL)
    {
        // 账号不存在
        if (result != NULL)
        {
            mysql_free_result(result);
        }

        res.type = 1; // 登录失败
        strcpy(res.msg, "account not exist");
        return;
    }

    // 账号存在，再检查密码是否正确，交给 MySQL 自己算 MD5
    if (result != NULL)
    {
        mysql_free_result(result);
    }

    memset(sql, 0, sizeof(sql));
    snprintf(sql,
        sizeof(sql),
        "SELECT nickname FROM user_info "
        "WHERE account = '%s' AND passwd_md5 = MD5('%s') LIMIT 1",
        req.account,
        req.pwd);

    result = NULL;
    ok = m_db->execQuery(sql, result);
    if (!ok)
    {
        res.type = 4;
        strcpy(res.msg, "db query error");
        return;
    }

    row = NULL;
    if (result != NULL)
    {
        row = mysql_fetch_row(result);
    }

    if (row == NULL)
    {
        // 密码不对
        if (result != NULL)
        {
            mysql_free_result(result);
        }

        res.type = 1; // 登录失败
        strcpy(res.msg, "password error");
        return;
    }

    // 到这里说明密码也对了，登录成功
    if (result != NULL)
    {
        mysql_free_result(result);
    }

    res.type = 3; // 成功
    strcpy(res.msg, "login ok");

    // 顺便更新一下最后登录时间，失败也无所谓，这里不再额外处理返回值
    memset(sql, 0, sizeof(sql));
    snprintf(sql,
        sizeof(sql),
        "UPDATE user_info SET last_login = NOW() WHERE account = '%s'",
        req.account);
    m_db->execUpdate(sql);
}


void UserInfoOp::doRegister(const regist& req, RESUSER& res)
{
    memset(&res, 0, sizeof(res));

    if (m_db == NULL || !m_db->isConnected())
    {
        res.type = 4;
        strcpy(res.msg, "db not connected");
        return;
    }

    char sql[256];

    // 1. 先检查账号是否已经存在
    memset(sql, 0, sizeof(sql));
    snprintf(sql,
        sizeof(sql),
        "SELECT user_id FROM user_info "
        "WHERE account = '%s' LIMIT 1",
        req.account);

    MYSQL_RES* result = NULL;
    bool ok = m_db->execQuery(sql, result);
    if (!ok)
    {
        res.type = 4;
        strcpy(res.msg, "db query error");
        return;
    }

    MYSQL_ROW row = NULL;
    if (result != NULL)
    {
        row = mysql_fetch_row(result);
    }

    if (row != NULL)
    {
        // 已经有这个账号了
        if (result != NULL)
        {
            mysql_free_result(result);
        }

        res.type = 1; // 注册失败
        strcpy(res.msg, "account exists");
        return;
    }

    if (result != NULL)
    {
        mysql_free_result(result);
    }

    // 2. 插入新用户，密码直接用 MySQL 的 MD5()
    memset(sql, 0, sizeof(sql));
    snprintf(sql,
        sizeof(sql),
        "INSERT INTO user_info "
        "(account, passwd_md5, nickname, register_time, status) "
        "VALUES ('%s', MD5('%s'), '%s', NOW(), 1)",
        req.account,
        req.pwd,
        req.nickname);

    ok = m_db->execUpdate(sql);
    if (!ok)
    {
        res.type = 4;
        strcpy(res.msg, "db insert error");
        return;
    }

    // 注册成功
    res.type = 3;
    strcpy(res.msg, "register ok");
}