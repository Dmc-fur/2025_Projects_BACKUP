#include "CPatient.h"
using namespace std;


CPatient::CPatient(const string& phone_number, const string& pwd, const string& name, const string& identity)
{
	this->phone_number = phone_number;
	this->pwd = pwd;
	this->name = name;
	this->identity = identity;
}


CPatient::~CPatient() {
}


//  --------  GET && SET  -------- 
string CPatient::getPhoneNumber() {
    return phone_number;
}

string CPatient::getPwd() {
    return pwd;
}

string CPatient::getName() {
    return name;
}

string CPatient::getIdentity() {
    return identity;
}

void CPatient::setPhoneNumber(const string& newPhoneNumber) {
    phone_number = newPhoneNumber;
}

void CPatient::setPwd(const string& newPwd) {
    pwd = newPwd;
}

void CPatient::setName(const string& newName) {
    name = newName;
}

void CPatient::setIdentity(const string& newIdentity) {
    identity = newIdentity;
}
