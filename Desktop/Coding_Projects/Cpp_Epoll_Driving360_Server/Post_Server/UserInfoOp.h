#pragma once
#include "DBConnect.h"
#include "protocol.h"

// 处理 user_info 表相关的操作，先只做登录
class UserInfoOp
{
public:
    UserInfoOp(DBConnect* db);

    // 登录校验，填充 RESUSER
    void checkLogin(const login& req, RESUSER& res);

    // 注册新用户
    void doRegister(const regist& req, RESUSER& res);

private:
    DBConnect* m_db;
};
