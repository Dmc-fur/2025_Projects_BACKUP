#include "CDoctor.h"
using namespace std;

CDoctor::CDoctor(int id, const string& name, const string& pwd, int departmentId, const string& position , const string& info)
{
 	this->id = id;
    this->name = name;
    this->pwd = pwd;
    this->departmentId = departmentId;
    this->position = position;
    this->info = info;
}

CDoctor::~CDoctor() {
    
}


// ------------- Getter 函数实现 ------------- 
int CDoctor::getId() {
    return id;
}

string CDoctor::getName() {
    return name;
}

string CDoctor::getPwd() {
    return pwd;
}

int CDoctor::getDepartmentId() {
    return departmentId;
}

string CDoctor::getPosition() {
    return position;
}

string CDoctor::getInfo() {
    return info;
}

//  ------------- Setter 函数实现 ------------- 
void CDoctor::setId(int newId) {
    id = newId;
}

void CDoctor::setName(string newName) {
    name = newName;
}

void CDoctor::setPwd(string newPwd) {
    pwd = newPwd;
}

void CDoctor::setDepartmentId(int newDepartmentId) {
    departmentId = newDepartmentId;
}

void CDoctor::setPosition(string newPosition) {
    position = newPosition;
}

void CDoctor::setInfo(string newInfo) {
    info = newInfo;
}

