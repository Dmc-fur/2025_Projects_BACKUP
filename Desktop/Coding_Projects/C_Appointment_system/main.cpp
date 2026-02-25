#include <iostream>
#include <stdio.h>

#include "CPatient.h"
#include "CDoctor.h"
#include "CData.h"
#include "CTable.h"

#include "CLoginWin.h" 
#include "CRegistWin.h"
#include "CAdminWin.h"
#include "CDoctorWin.h"
#include "CPatientWin.h"
#include "CWelcomeWin.h"

using namespace std;

void Data_Test();	void Table_Test();

/*	typedef enum Menu{
		MENU_EXIT,	MENU_WELCOME,	MENU_LOGIN,		MENU_REGIST,	//2
		MENU_PATIENT,	MENU_DOCTOR,	MENU_ADMIN	//5
	}MENU_INDEX;	*/


int main()
{
	srand(time(0));
	CData::initDoctor();
	CData::initUser();
	CData::initAppointment();
	
	//  ------------------------------------------------------------  用数组下标切换 
	CWelcomeWin* CWelcomeMenu = new CWelcomeWin(0,0,30,25);
	CLoginWin* CLogInMenu = new CLoginWin(0, 0, 30, 25);
	CRegistWin* CRegistMenu = new CRegistWin(0,0,30,25);
	CAdminWin* CAdminMenu = new CAdminWin(0, 0, 30, 25);
	CDoctorWin* CDoctorMenu = new CDoctorWin(0, 0, 30, 25);
	CPatientWin* CPatientMenu = new CPatientWin(0,0,30,25);
	
	MENU_INDEX status = MENU_WELCOME;	
	while( status!=MENU_EXIT )
	{
		switch(status)
		{
			case MENU_WELCOME:{
				CWelcomeMenu->showWindow();
				CWelcomeMenu->winRun();
				status = CWelcomeMenu->doAction();
				break;
			}
			case MENU_LOGIN:{
				CLogInMenu->showWindow();
				CLogInMenu->winRun();
				status = CLogInMenu->doAction();
				break;
			}
			case MENU_REGIST:{
				CRegistMenu->showWindow();
				CRegistMenu->winRun();
				status = CRegistMenu->doAction();
				break;
			}
			case MENU_PATIENT:{
				CPatientMenu->UpdateWelcome();
				CPatientMenu->showWindow();
				CPatientMenu->winRun();
				status = CPatientMenu->doAction();
				break;
			}
			case MENU_DOCTOR:{
				CDoctorMenu->UpdateWelcome();
				CDoctorMenu->showWindow();
				CDoctorMenu->winRun();
				status = CDoctorMenu->doAction();
				break;
			}
			case MENU_ADMIN:{
				CAdminMenu->showWindow();
				CAdminMenu->winRun();
				status = CAdminMenu->doAction();
				break;
			}
		} 
	}
	
	gotoxy(0,27);
	cout<<"程序退出中，正在执行数据更新"<<endl;
	CData::updateUser();
	CData::updateDoctor();
	CData::updateAppointment();
	cout<<"数据更新完毕，程序正常退出"<<endl;
	
	return 0;
}

void Table_Test(){
	vector<string> header;
    header.push_back("姓名");
    header.push_back("学号");
    header.push_back("成绩");

    list< vector<string> > data;

    vector<string> row1;
    row1.push_back("张三");
    row1.push_back("2023001");
    row1.push_back("95");
    data.push_back(row1);

    vector<string> row2;
    row2.push_back("李四");
    row2.push_back("2023002");
    row2.push_back("89");
    data.push_back(row2);

    vector<string> row3;
    row3.push_back("王五");
    row3.push_back("2023003");
    row3.push_back("78");
    data.push_back(row3);
    CTable table(2, 2, 10, 3, header, data, 5, 3);
    table.paintTable();
    system("pause");
    table.paintData();
    system("pause");
}

void Data_Test() {
    // 1. 初始化
    CData::initUser();
    CData::initDoctor();

    // 2. 添加新用户和新医生
    CPatient* newPatient = new CPatient("13800000003", "abc123", "王五", "320311199303031234");
    CData::addUser(newPatient);

    CDoctor* newDoctor = new CDoctor(1003, "C医生", "abc123", 3, "门诊333", "医德高尚、经验丰富");
    CData::addDoctor(newDoctor);

    // 3. 更新写入所有内容
    CData::updateUser();
    CData::updateDoctor();

    // 4. 显示所有数据（验证）
    cout << "\n=== 所有患者 ===" << endl;
    map<string, CPatient*>::iterator it1;
    for (it1 = CData::userMap.begin(); it1 != CData::userMap.end(); ++it1) {
        CPatient* p = it1->second;
        cout << p->getPhoneNumber() << " "
             << p->getPwd() << " "
             << p->getName() << " "
             << p->getIdentity() << endl;
    }

    cout << "\n=== 所有医生 ===" << endl;
    list<CDoctor*>::iterator it2;
    for (it2 = CData::doctorList.begin(); it2 != CData::doctorList.end(); ++it2) {
        CDoctor* d = *it2;
        cout << d->getId() << " "
             << d->getName() << " "
             << d->getPwd() << " "
             << d->getDepartmentId() << " "
             << d->getPosition() << " "
             << d->getInfo() << endl;
    }
}
