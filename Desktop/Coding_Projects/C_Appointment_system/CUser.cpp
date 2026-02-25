#include "CUser.h"
using namespace std;

CUser::CUser(int id, const string& name,  const string& pwd, Role role) {
    this->id = id;
    this->name = name;
    this->pwd = pwd;
    this->role = role;
}


CUser::~CUser() {
    
}


int CUser::getId() {
    return id;
}

string CUser::getName() {
    return name;
}

string CUser::getPwd() {
    return pwd;
}

Role CUser::getRole() {
    return role;
}


void CUser::setId(int id) {
    this->id = id;
}

void CUser::setName(const std::string& name) {
    this->name = name;
}

void CUser::setPwd(const std::string& pwd) {
    this->pwd = pwd;
}

void CUser::setRole(Role role) {
    this->role = role;
}
