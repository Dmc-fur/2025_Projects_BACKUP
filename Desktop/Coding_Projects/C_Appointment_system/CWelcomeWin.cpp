#include "CWelcomeWin.h"
using namespace std;

CWelcomeWin::CWelcomeWin(int x,int y,int w,int h)
:CWindow(x,y,w,h)
{
	RoleSelect = 0;
	
	title = new CLabel(15, 2, "欢迎来到OmO预约管理系统");
    loginButton = new CButton(10, 7, 15, 3, "           登录");
    registButton = new CButton(10, 12, 15, 3, "           注册");
    exitButton = new CButton(10, 17, 15, 3, "           退出");
    OMOflag = new CLabel(30, 23, "学号：OMO250404 - Dmc");
    
    // 添加控件到窗口
    addControl(title);
    addControl(loginButton);
    addControl(registButton);
    addControl(exitButton);
    addControl(OMOflag);
}


CWelcomeWin::~CWelcomeWin(){
	delete title;
    delete loginButton;
    delete registButton;
    delete exitButton;
    delete OMOflag;
}

MENU_INDEX CWelcomeWin::doAction(){
	int user_index = -1;
	switch(this->ctrlIndex)
	{
		case 1:	return MENU_LOGIN;
		case 2:	return MENU_REGIST; 
		case 3:	return MENU_EXIT;
	}
	
}
