#ifndef _CUSER_H_
#define _CUSER_H_
#include "Ctools.h"

// 定义用户角色枚举
typedef enum {
    ADMIN = 1,    // 管理员
    DOCTOR,       // 医生
    PATIENT         // 患者
} Role;

// 用户类定义
class CUser {
public:
    CUser(int id, const std::string& name, const std::string& pwd, Role role);
    ~CUser();
    
    int getId();
    std::string getName();
    std::string getPwd();
    Role getRole();
    
    void setId(int id);
    void setName(const std::string& name);
    void setPwd(const std::string& pwd);
    void setRole(Role role);
    
private:
    int id;
    std::string name;
    std::string pwd;
    Role role;
};

#endif
