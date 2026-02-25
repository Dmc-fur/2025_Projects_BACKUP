#pragma once
#include <map>
#include <string>
#include <time.h>
#include <pthread.h>

class VCodeManager
{
public:
    // 单例获取
    static VCodeManager& instance();

    // 设置 / 覆盖某个账号的验证码
    void setCode(const std::string& account, const std::string& code);

    // 校验验证码（正确且未过期返回 true）
    bool checkCode(const std::string& account, const std::string& code);

    // 注册成功后，主动清空这个账号的验证码
    void clearCode(const std::string& account);

private:
    VCodeManager();
    ~VCodeManager();
    VCodeManager(const VCodeManager&) = delete;
    VCodeManager& operator=(const VCodeManager&) = delete;

    struct Item
    {
        std::string code;
        time_t expire;
    };

    std::map<std::string, Item> m_map;
    pthread_mutex_t m_mutex;
    int m_expireSeconds;
};
