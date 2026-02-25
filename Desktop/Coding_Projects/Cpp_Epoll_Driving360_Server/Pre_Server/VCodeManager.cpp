#include "VCodeManager.h"
#include <iostream>
using namespace std;

VCodeManager::VCodeManager()
{
    // 验证码有效期，单位秒，这里先写 5 分钟
    m_expireSeconds = 300;
    pthread_mutex_init(&m_mutex, NULL);
}

VCodeManager::~VCodeManager()
{
    pthread_mutex_destroy(&m_mutex);
}

VCodeManager& VCodeManager::instance()
{
    static VCodeManager inst;
    return inst;
}

void VCodeManager::setCode(const std::string& account, const std::string& code)
{
    pthread_mutex_lock(&m_mutex);

    Item item;
    item.code = code;
    item.expire = time(NULL) + m_expireSeconds;

    m_map[account] = item;

    cout << "[VCodeManager] setCode, account = " << account
        << " code = " << code << endl;

    pthread_mutex_unlock(&m_mutex);
}

bool VCodeManager::checkCode(const std::string& account, const std::string& code)
{
    pthread_mutex_lock(&m_mutex);

    auto it = m_map.find(account);
    if (it == m_map.end())
    {
        cout << "[VCodeManager] checkCode fail, not found, account = "
            << account << endl;
        pthread_mutex_unlock(&m_mutex);
        return false;
    }

    time_t now = time(NULL);
    if (now > it->second.expire)
    {
        cout << "[VCodeManager] checkCode fail, expired, account = "
            << account << endl;
        // 过期了顺手清掉
        m_map.erase(it);
        pthread_mutex_unlock(&m_mutex);
        return false;
    }

    bool ok = (it->second.code == code);
    if (!ok)
    {
        cout << "[VCodeManager] checkCode fail, code not match, account = "
            << account << " input = " << code
            << " expect = " << it->second.code << endl;
    }
    else
    {
        cout << "[VCodeManager] checkCode success, account = "
            << account << endl;
    }

    pthread_mutex_unlock(&m_mutex);
    return ok;
}

void VCodeManager::clearCode(const std::string& account)
{
    pthread_mutex_lock(&m_mutex);

    auto it = m_map.find(account);
    if (it != m_map.end())
    {
        m_map.erase(it);
        cout << "[VCodeManager] clearCode, account = " << account << endl;
    }

    pthread_mutex_unlock(&m_mutex);
}
