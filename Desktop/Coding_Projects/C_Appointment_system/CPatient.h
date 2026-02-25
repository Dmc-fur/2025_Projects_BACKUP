#ifndef _CPATIENT_H_
#define _CPATIENT_H_

#include "CTools.h"
using namespace std;

class CPatient{
	private:
    string phone_number; // 手机号码【作为标识】 
    string pwd;          // 密码
    string name;         // 姓名
    string identity;     // 身份证	【unique】 18位 XXXXXXXXXXXXXXXXXX 

public:
    CPatient(const string& phone_number, const string& pwd, const string& name, const string& identity);
    ~CPatient();

    // --- Get ---
    string getPhoneNumber();
    string getPwd();
    string getName();
    string getIdentity();

    // --- Set ---
    void setPhoneNumber(const string& newPhoneNumber);
    void setPwd(const string& newPwd);
    void setName(const string& newName);
    void setIdentity(const string& newIdentity);
};

#endif
