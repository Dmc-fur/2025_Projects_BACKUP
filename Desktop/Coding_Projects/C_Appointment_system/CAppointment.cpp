#include "CAppointment.h"

CAppointment::CAppointment(int id, const string& patientPhone, const string& appointmentDate, 
                         const string& timeSlot, int departmentId, int doctorId, 
                         const string& description, const string& doctorAdvice, 
                         AppointmentStatus status) {
    this->id = id;
    this->patientPhone = patientPhone;
    this->appointmentDate = appointmentDate;
    this->timeSlot = timeSlot;
    this->departmentId = departmentId;
    this->doctorId = doctorId;
    this->createTime = getTodayDate(); // 使用CTools.h中的getTodayDate()函数
    this->description = description;
    this->doctorAdvice = doctorAdvice;
    this->status = status;
}

CAppointment::~CAppointment() {
	
}

// ------------ Getter 方法实现 ------------
int CAppointment::getId() const {
    return id;
}

string CAppointment::getPatientPhone() const {
    return patientPhone;
}

string CAppointment::getAppointmentDate() const {
    return appointmentDate;
}

string CAppointment::getTimeSlot() const {
    return timeSlot;
}

int CAppointment::getDepartmentId() const {
    return departmentId;
}

int CAppointment::getDoctorId() const {
    return doctorId;
}

string CAppointment::getCreateTime() const {
    return createTime;
}

string CAppointment::getDescription() const {
    return description;
}

string CAppointment::getDoctorAdvice() const {
    return doctorAdvice;
}

AppointmentStatus CAppointment::getStatus() const {
    return status;
}

string CAppointment::getStatusString() const {
    switch(status) {
        case APPOINTMENT_PENDING: return "待取号";
        case APPOINTMENT_CANCELED: return "取消";
        case APPOINTMENT_WAITING: return "待就诊";
        case APPOINTMENT_COMPLETED: return "已就诊";
        case APPOINTMENT_MISSED: return "过号";
        default: return "未知状态";
    }
}

string CAppointment::getDepartmentName() const {
    switch(departmentId) {
        case 1:  return "内科";
        case 2:  return "外科";
        case 3:  return "儿科";
        case 4:  return "妇产科";
        case 5:  return "眼科";
        default: return "未知科室";
    }
}

// ------------ Setter 方法实现 ------------
void CAppointment::setId(int newId) {
    id = newId;
}

void CAppointment::setPatientPhone(const string& newPhone) {
    patientPhone = newPhone;
}

void CAppointment::setAppointmentDate(const string& newDate) {
    appointmentDate = newDate;
}

void CAppointment::setTimeSlot(const string& newTimeSlot) {
    timeSlot = newTimeSlot;
}

void CAppointment::setDepartmentId(int newDepartmentId) {
    departmentId = newDepartmentId;
}

void CAppointment::setDoctorId(int newDoctorId) {
    doctorId = newDoctorId;
}

void CAppointment::setCreateTime(const string& newCreateTime) {
    createTime = newCreateTime;
}

void CAppointment::setDescription(const string& newDescription) {
    description = newDescription;
}

void CAppointment::setDoctorAdvice(const string& newAdvice) {
    doctorAdvice = newAdvice;
}

void CAppointment::setStatus(AppointmentStatus newStatus) {
    status = newStatus;
}
