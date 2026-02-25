#ifndef _CAPPOINTMENT_H_
#define _CAPPOINTMENT_H_

#include "CTools.h"

using namespace std;

// 预约状态枚举
typedef enum {
    APPOINTMENT_PENDING,    // 待取号
    APPOINTMENT_CANCELED,   // 取消
    APPOINTMENT_WAITING,    // 待就诊
    APPOINTMENT_COMPLETED,  // 已就诊
    APPOINTMENT_MISSED      // 过号
} AppointmentStatus;

class CAppointment {
private:
    int id;                 // 预约id
    string patientPhone;    // 预约患者的手机号
    string appointmentDate; // 预约日期（YYYY.MM.DD格式）
    string timeSlot;        // 预约时间段（"09:00-12:00"或"14:00-18:00"）
    int departmentId;       // 科室id
    int doctorId;           // 医生id
    string createTime;      // 预约创建的时间（YYYY.MM.DD格式）
    string description;     // 自己描述
    string doctorAdvice;    // 医生医嘱
    AppointmentStatus status; // 预约状态

public:
    // 构造函数
    CAppointment(int id, const string& patientPhone, const string& appointmentDate, 
                const string& timeSlot, int departmentId, int doctorId, 
                const string& description = "", const string& doctorAdvice = "", 
                AppointmentStatus status = APPOINTMENT_PENDING);
    
    // 析构函数
    ~CAppointment();

    // ------------ Getter 方法 ------------
    int getId() const;
    string getPatientPhone() const;
    string getAppointmentDate() const;
    string getTimeSlot() const;
    int getDepartmentId() const;
    int getDoctorId() const;
    string getCreateTime() const;
    string getDescription() const;
    string getDoctorAdvice() const;
    AppointmentStatus getStatus() const;
    string getStatusString() const; // 返回状态字符串表示
    string getDepartmentName() const;

    // ------------ Setter 方法 ------------
    void setId(int newId);
    void setPatientPhone(const string& newPhone);
    void setAppointmentDate(const string& newDate);
    void setTimeSlot(const string& newTimeSlot);
    void setDepartmentId(int newDepartmentId);
    void setDoctorId(int newDoctorId);
    void setCreateTime(const string& newCreateTime);
    void setDescription(const string& newDescription);
    void setDoctorAdvice(const string& newAdvice);
    void setStatus(AppointmentStatus newStatus);
};

#endif
