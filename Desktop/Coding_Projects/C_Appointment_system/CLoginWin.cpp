#include "CLoginWin.h"
#include "CUser.h"
#include "CComboBox.h"
#include <cstdlib>	//for atoi

using namespace std;

string ADMIN_NAME = CData::ADMIN_NAME;
string ADMIN_PWD = CData::ADMIN_PWD;
map<string, CPatient*>& userMap = CData::userMap;
list<CDoctor*>& doctorList = CData::doctorList;

CLoginWin::CLoginWin(int x,int y,int w,int h)
:CWindow(x,y,w,h)
{
	RoleSelect = 0;
	
	title = new CLabel(20, 2, "登录");
    userLabel = new CLabel(5, 5, "账 号：");
    userEdit = new CEdit(15, 5, 10, 3, 11, 0, 2, "");	//2
    pwdLabel = new CLabel(5, 10, "密 码：");
    pwdEdit = new CEdit(15, 10, 10, 3, 6, 1, 2, "");	//4
    roleLabel = new CLabel(5, 13, "角 色："); 
    roleButton = new CButton(17, 12, 6, 3, "  User");//6
    loginButton = new CButton(7, 20, 5, 3, "  登录");
    gobackButton = new CButton(23, 20, 5, 3, "  返回");
    
    
    vector<string> roles;
	roles.push_back("  User   ");
	roles.push_back("  Doctor");
	roles.push_back("  Admin  ");
	roleCombo = new CComboBox(17, 12, 6, 3, roles);
    
    
    // 添加控件到窗口
    addControl(title);
    addControl(userLabel);
    addControl(userEdit);
    addControl(pwdLabel);
    addControl(pwdEdit);
    addControl(roleLabel);
    addControl(roleButton);
    addControl(loginButton);
    addControl(gobackButton);
}


CLoginWin::~CLoginWin(){
	delete title;
    delete userLabel;
    delete userEdit;
    delete pwdLabel;
    delete pwdEdit;
    delete loginButton;
    delete gobackButton;
    delete roleLabel;
    delete roleButton;
    delete roleCombo;
}

MENU_INDEX CLoginWin::doAction(){
	int user_index = -1;
	switch(this->ctrlIndex)
	{
		case 6:
			roleCombo->showWindow();
			roleCombo->winRun();
			RoleSelect = roleCombo->getctrlIndex();
			//cout<<"RoleSelect!! 下标 == "<<RoleSelect<<endl;
			//system("pause") ;
			switch(RoleSelect){
				case 0:
					roleButton->setContent("  User");
					break;
				case 1:
					roleButton->setContent("  Doctor");
					break;
				case 2:
					roleButton->setContent("  Admin");
					break;
			} 
			return MENU_LOGIN;
			
		case 7://登录
			//没有表单验证 
			if(LogInVerify() > 0)
			{
				gotoxy(0,25);
				cout<<"登录成功！"<<endl;
				system("pause");
				switch(RoleSelect){
					case 0: return MENU_PATIENT;
					case 1:	return MENU_DOCTOR;
					case 2:	return MENU_ADMIN;
				} 
			}
			else return MENU_LOGIN; 

		case 8: //返回
			return MENU_WELCOME;
	}
	
}


int CLoginWin::LogInVerify()
{
	int user_index=-1;
	int i;
	const string id = userEdit->getContent();
	const string pwd = pwdEdit->getContent();
	switch(RoleSelect)
	{
		case 0:
		{
			// map<string,CPatient*> CData::userMap;
			map<string, CPatient*>::iterator it = userMap.find(id);
			if(it != userMap.end() && it->second->getPwd() == pwd)
			{	//防止访问非法内存 
				CData::Selected_User = it->second;
				return 1;	
			}
			break;
		}
		case 1:
		{
			// list<CDoctor*> CData::doctorList;
			list<CDoctor*>::iterator it;
			it = doctorList.begin();
			int id_num = atoi(id.c_str()) ;
			while (it != doctorList.end())
			{
			    if ( (*it)->getId() == id_num && (*it)->getPwd() == pwd)
				{
					CData::Selected_Doctor = *it;	//解引用迭代器得到指针
					return 1;
				} 
			    ++it;
			}
			break;
		}
		case 2:
			if(id == ADMIN_NAME && pwd == ADMIN_PWD) return 1;
			break;
	}
	
	user_index = -1; 
	MessageBox(NULL, "信息不匹配，请重新输入", "错误提示", MB_OK | MB_ICONINFORMATION);
	this->ctrlArr[2]->ReSetContent();	//清空已有的信息 
	this->ctrlArr[4]->ReSetContent();
	
	return 0;	//登入失败 
}




