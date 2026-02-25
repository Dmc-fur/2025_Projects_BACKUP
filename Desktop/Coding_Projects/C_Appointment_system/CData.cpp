#include "CData.h"
#include <fstream>	//文件流 input output 

//初始化静态成员
//数据类型 类名::静态成员名称 = 值;
map<string,CPatient*> CData::userMap;
list<CDoctor*> CData::doctorList;
list<CAppointment*> CData::appointmentList;
string CData::ADMIN_NAME = "admindmc";
string CData::ADMIN_PWD = "123456";

CPatient* CData::Selected_User = NULL;
CDoctor* CData::Selected_Doctor = NULL;

CAppointment* CData::findAppointmentByID(int id) 
{
    std::list<CAppointment*>::iterator it;
    for (it = appointmentList.begin(); it != appointmentList.end(); ++it) {
        if ((*it)->getId() == id) return *it; 
    }
    return NULL;  // 遍历结束未找到
}


void CData::initAppointment()
{
    fstream file("data/appointment.txt", ios::in | ios::out | ios::app);
    if (!file.is_open()) {
        cerr << "无法打开 data/appointment.txt！初始化失败" << endl;
        return;
    }

    file.seekg(0, ios::end);
    int count = file.tellg();

    if(count <= 0) {
        // 如果文件为空，初始化一些测试预约数据
        CAppointment* a1 = new CAppointment(1, "11111111111", "2025.07.17", 
                                           "09:00-12:00", 1, 1001, 
                                           "感冒发烧", "暂无", APPOINTMENT_PENDING);
        CAppointment* a2 = new CAppointment(2, "11111111111", "2025.07.12", 
                                   			"14:00-18:00", 1, 1002, 
                                   			"腹痛腹泻", "饮食清淡，按时服药", APPOINTMENT_COMPLETED);
        CAppointment* a3 = new CAppointment(3, "12222222222", "2025.07.19", 
                                   			"09:00-12:00", 3, 1003, 
                                   			"儿童发热", "暂无", APPOINTMENT_PENDING);
        CAppointment* a4 = new CAppointment(4, "11111111111", getTodayDate() , 
                                           "14:00-18:00", 1, 1001, 
                                           "定期复查", "暂无", APPOINTMENT_WAITING);
		CAppointment* a5 = new CAppointment(5, "11133355555", "2025.07.18", 
                                           "14:00-18:00", 2, 1003, 
                                           "膝盖疼痛", "建议休息两周", APPOINTMENT_COMPLETED);
        
        
        appointmentList.push_back(a1);
        appointmentList.push_back(a2);
        appointmentList.push_back(a3);
		appointmentList.push_back(a4);
		appointmentList.push_back(a5);
        
        // 写入文件
        list<CAppointment*>::iterator it;
        for(it = appointmentList.begin(); it != appointmentList.end(); ++it) {
            CAppointment* a = *it;
            file << a->getId() << " " << a->getPatientPhone() << " "
                 << a->getAppointmentDate() << " " << a->getTimeSlot() << " "
                 << a->getDepartmentId() << " " << a->getDoctorId() << " "
                 << a->getDescription() << " " << a->getDoctorAdvice() << " "
                 << a->getStatus() << endl;
        }
        file.flush();
    }
    else {
        // 文件不为空，读取数据
        file.seekg(0, ios::beg);
        
        int id, deptId, doctorId, status;
        string patientPhone, appointmentDate, timeSlot, createTime;
        string description, doctorAdvice;
        
        while(file.peek() != EOF) 
		{
            file >> id >> patientPhone >> appointmentDate >> timeSlot
                 >> deptId >> doctorId >> description >> doctorAdvice >> status;
            
            // 创建预约对象并添加到列表
            CAppointment* tempAppointment = new CAppointment(id, patientPhone,appointmentDate, timeSlot, 
															deptId, doctorId,description, doctorAdvice, (AppointmentStatus)status);
            appointmentList.push_back(tempAppointment);
//	        cout<<"Test -- "<<id<<"  "<<patientPhone<<"  "<<appointmentDate<<"  "<<timeSlot<<"  "<<deptId<<"  "<<doctorId<<"  ";
//	        cout<<endl<<"       "<<description<<"  "<<doctorAdvice<<"  status:"<<status<<endl;
//	        system("pause");
        }
    }
    file.close();
}

void CData::addAppointment(CAppointment* newAppointment)
{
    fstream file("data/appointment.txt", ios::out | ios::app);
    if (!file.is_open()) {
        cout << "无法打开 data/appointment.txt 追加写入！" << endl;
        return;
    }

    appointmentList.push_back(newAppointment);
    
    // 写入文件
    file << newAppointment->getId() << " " << newAppointment->getPatientPhone() << " "
         << newAppointment->getAppointmentDate() << " " << newAppointment->getTimeSlot() << " "
         << newAppointment->getDepartmentId() << " " << newAppointment->getDoctorId() << " "
         << newAppointment->getDescription() << " " << newAppointment->getDoctorAdvice() << " "
         << newAppointment->getStatus() << endl;
    
    file.flush();
    file.close();
}

void CData::updateAppointment()
{
    fstream file("data/appointment.txt", fstream::out | fstream::trunc);
    if (!file.is_open()) {
        cout << "无法打开 data/appointment.txt！更新失败" << endl;
        return;
    }

    list<CAppointment*>::iterator it;
    for(it = appointmentList.begin(); it != appointmentList.end(); ++it) {
        CAppointment* a = *it;
        file << a->getId() << " " << a->getPatientPhone() << " "
             << a->getAppointmentDate() << " " << a->getTimeSlot() << " "
             << a->getDepartmentId() << " " << a->getDoctorId() << " "
             << a->getDescription() << " " << a->getDoctorAdvice() << " "
             << a->getStatus() << endl;
    }

    file.flush();
    file.close();
}

list<CAppointment*> CData::findAppointmentByPatient_phone_number(string phone_number)
{
    list<CAppointment*> result;
    list<CAppointment*>::iterator it;
    
    for(it = appointmentList.begin(); it != appointmentList.end(); ++it) {
        if((*it)->getPatientPhone() == phone_number) {
            result.push_back(*it);
        }
    }
    
    return result;
}

list<CAppointment*> CData::findAppointmentByDoctor_Id(int id)
{
    list<CAppointment*> result;
    list<CAppointment*>::iterator it;
    
    for(it = appointmentList.begin(); it != appointmentList.end(); ++it) {
        if((*it)->getDoctorId() == id) {
            result.push_back(*it);
        }
    }
    
    return result;
}

void CData::initUser()
{
    fstream file("data/patient.txt", ios::in | ios::out | ios::app);
    if (!file.is_open()) {
        cout << "无法打开 data/patient.txt！初始化失败" << endl;
        return;
    }

    file.seekg(0, ios::end);
    int count = file.tellg();

    if (count <= 0)
	{
        CPatient* p1 = new CPatient("11111111111", "123456", "张三", "333333333333333333");
        CPatient* p2 = new CPatient("11133355555", "123456", "里四", "321321321321321321");
		CPatient* p3 = new CPatient("12222222222", "123456", "王八", "321111111111111123");
		CPatient* p4 = new CPatient("12332155552", "123456", "陈康", "333111111666111111");

        userMap[p1->getPhoneNumber()] = p1;
        userMap[p2->getPhoneNumber()] = p2;
        userMap[p3->getPhoneNumber()] = p3;
        userMap[p4->getPhoneNumber()] = p4;
        
        map<string, CPatient*>::iterator it;
        for (it = userMap.begin(); it != userMap.end(); ++it)
	    {
	        CPatient* p = it->second;	//it->second 访问的是这个 pair 中的 value 部分，即 CPatient* 
	        file << p->getPhoneNumber() << " " << p->getPwd() << " "
	             << p->getName() << " " << p->getIdentity() << endl;
	    }
	    
        file.flush();
    }
	else
	{
        file.seekg(0, ios::beg);

        string phone, pwd, name, identity;
        while (file.peek()!=EOF) 
		{
        	file >> phone >> pwd >> name >> identity;
            userMap[phone] = new CPatient(phone, pwd, name, identity);
        }
    }
    file.close();
}

void CData::addUser(CPatient* newuser)
{
    fstream file("data/patient.txt", ios::out | ios::app);
    if (!file.is_open()) {
        cout << "无法打开 data/patient.txt 追加写入！" << endl;
        return;
    }

    userMap[newuser->getPhoneNumber()] = newuser;

    cout << "写入用户："
         << newuser->getPhoneNumber() << ' ' << newuser->getPwd() << ' '
         << newuser->getName()        << ' ' << newuser->getIdentity() << endl;

    file << newuser->getPhoneNumber() << ' ' << newuser->getPwd() << ' '
         << newuser->getName()        << ' ' << newuser->getIdentity() << endl;

    file.flush();
    file.close();
}

void CData::updateUser()
{
    fstream file("data/patient.txt", fstream::out | fstream::trunc);
    if (!file.is_open()) {
	    cout << "无法打开 data/patient.txt！更新失败" << endl;
	    return;
    }
    map<string, CPatient*>::iterator it;
    for (it = userMap.begin(); it != userMap.end(); ++it)
    {
        CPatient* p = it->second;	//it->second 访问的是这个 pair 中的 value 部分，即 CPatient* 
        file << p->getPhoneNumber() << " " << p->getPwd() << " "
             << p->getName() << " " << p->getIdentity() << endl;
    }

    file.flush();
    file.close();
}


// ----------------------------------- DOCTOR ----------------------------------- //

CDoctor* CData::findDoctorById(int id)
{
    list<CDoctor*>::iterator it;
    
    // 遍历医生列表
    for (it = doctorList.begin(); it != doctorList.end(); ++it) 
	{
        if ((*it)->getId() == id) {
            return *it;  // 找到匹配的医生，返回指针
        }
    }
    return NULL;
}

void CData::initDoctor()
{
	fstream file("data/doctor.txt", fstream::in | fstream::out| fstream::app);
    if (!file.is_open()) {
	    cerr << "无法打开 data/doctor.txt！初始化失败" << endl;
	    return;
    }
	//判断是否可以被打开
	//定位到末尾，计算文件大小
	//若文件为空，初始化一个用户容器，文件空的，写入用户容器数据	
	if(file.is_open())
	{
		file.seekg(0, ios_base::end);
		int count = file.tellg();
		list<CDoctor*>::iterator it;
		if(count<=0)
		{
			CData::doctorList.push_back(new CDoctor(1001, "张医生", "123456", 1, "主治医师", "德高望重"));
			CData::doctorList.push_back(new CDoctor(1002, "王医生", "123456", 1, "住院医师", "妙手仁心"));
			CData::doctorList.push_back(new CDoctor(1003, "李医生", "123456", 2, "主治医师", "冷静 严谨"));
			CData::doctorList.push_back(new CDoctor(1004, "赵医生", "123456", 2, "副主任医师", "丰富手术经历"));
			CData::doctorList.push_back(new CDoctor(1005, "陈医生", "123456", 3, "主治医师", "耐心 手法稳"));
			CData::doctorList.push_back(new CDoctor(1006, "林医生", "123456", 3, "实习医师", "沟通清晰"));
			
			for(it=CData::doctorList.begin(); it!=CData::doctorList.end();++it)
			{
				file<< (*it)->getId()<<" "<< (*it)->getName()<<" "<< (*it)->getPwd()<<" "
					<< (*it)->getDepartmentId()<<" "<<(*it)->getPosition()<<" "<<(*it)->getInfo()<<endl;
			}
			file.flush();	
		}
		else
		{	//不为空 ，定位到开头，逐行读取数据 ->容器
			file.seekg(0, ios_base::beg);
			int id, deptId;
			string name, pwd, position, info;
			while(file.peek()!=EOF)
			{
				file >> id >> name >> pwd >> deptId >> position;
				// 读取完前5项后，读取剩余整行作为简介
			    file.get(); // 读取并丢弃前面的一个空格
			    getline(file, info); // 读取剩余整行，包含空格
				CData::doctorList.push_back(new CDoctor(id, name, pwd, deptId, position, info)); 
			}
		}
	}
	file.close(); 	
}


void CData::addDoctor(CDoctor* puser)
{
	//打开文件 
	fstream file("data/doctor.txt", fstream::in | fstream::out| fstream::app);
	if (!file.is_open()) {
        cout << "无法打开 data/doctor.txt 追加写入！" << endl;
        return;
    }
	//定位到文件末尾
	file.seekg(0, ios_base::end); 
	//写入数据
	CData::doctorList.push_back(puser);
	cout<<"写入数据："<<puser->getId()<<" "<< puser->getName()<<" "<< puser->getPwd()<<" "
		<< puser->getDepartmentId()<<" "<<puser->getPosition()<<" "<<puser->getInfo()<<endl;
		
	file<<puser->getId()<<" "<< puser->getName()<<" "<< puser->getPwd()<<" "
		<< puser->getDepartmentId()<<" "<<puser->getPosition()<<" "<<puser->getInfo()<<endl;
	file.flush();				 			 
	file.close(); 	
} 

void CData::updateDoctor()
{
	//打开文件 模式 
	fstream file("data/doctor.txt", fstream::trunc | fstream::out);
	if (!file.is_open()) {
	    cout << "无法打开 data/doctor.txt！更新失败" << endl;
	    return;
    }
	//list数据重新写入文件 
	list<CDoctor*>::iterator it;
	for(it=CData::doctorList.begin(); it!=CData::doctorList.end();++it)
	{
		file<< (*it)->getId()<<" "<< (*it)->getName()<<" "<< (*it)->getPwd()<<" "
			<< (*it)->getDepartmentId()<<" "<<(*it)->getPosition()<<" "<<(*it)->getInfo()<<endl;
	}
	file.flush();
	//关闭文件 
	file.close(); 	
}











