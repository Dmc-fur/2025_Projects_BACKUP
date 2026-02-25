#ifndef _CWELCOMEWIN_H_
#define _CWELCOMEWIN_H_
#include "CWindow.h"

class CWelcomeWin: public CWindow
{
	public:
		CWelcomeWin(int x,int y,int w,int h);
		~CWelcomeWin();
		MENU_INDEX doAction(); 
		
	private:
		int RoleSelect;
	    CLabel* title;          // 窗口标题
	    CButton* loginButton;   // 登录按钮
	    CButton* registButton;  // 注册按钮
	    CButton* exitButton;
	    CLabel* OMOflag;
};


#endif
