#ifndef _CDATA_H_
#define _CDATA_H_
#include <iostream>
#include "CDoctor.h"
#include "CPatient.h"
#include "CAppointment.h"
#include <list>
#include <map>
#include <vector>

using namespace std;

//CData  程序启动时加载文件中的数据到容器
//静态成员 数据共享 
class CData{
	public:
		static map<string,CPatient*> userMap;	//类外初始化 在全局数据区分配内存
		static list<CDoctor*> doctorList;
		static list<CAppointment*> appointmentList;
		
		static string ADMIN_NAME;
		static string ADMIN_PWD;
		
		static CPatient* Selected_User;
		static CDoctor* Selected_Doctor;
		
		static void initAppointment();
	    static void addAppointment(CAppointment* newAppointment);
	    static void updateAppointment();
	    static CAppointment* findAppointmentByID(int id);
	    static list<CAppointment*> findAppointmentByPatient_phone_number(string phone_number);
	    static list<CAppointment*> findAppointmentByDoctor_Id(int id);
		
		static void initDoctor();
		static void addDoctor(CDoctor* newdoctor);
		static void updateDoctor();
		static CDoctor* findDoctorById(int id);
		
		static void initUser();
		static void addUser(CPatient* newuser);
		static void updateUser();
		
}; 


#endif 
