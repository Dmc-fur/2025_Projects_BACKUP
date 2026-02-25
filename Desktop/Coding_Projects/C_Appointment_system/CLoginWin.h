#ifndef _CLOGINWIN_H_
#define _CLOGINWIN_H_
#include "CWindow.h"
#include "CComboBox.h"
#include "CUser.h"
#include "CData.h"

class CLoginWin: public CWindow
{
	public:
		CLoginWin(int x,int y,int w,int h);
		~CLoginWin();
		int LogInVerify();
		MENU_INDEX doAction(); 
		
	private:
		int RoleSelect;
	    CLabel* title;          // 窗口标题
	    CLabel* userLabel;
	    CEdit* userEdit;        // 用户名输入框
	    CLabel* pwdLabel;
	    CEdit* pwdEdit;         // 密码输入框
	    CButton* loginButton;   // 登录按钮
	    CButton* gobackButton;  // 返回按钮
	    CLabel* roleLabel; 
	    CButton* roleButton;
	    
	    CComboBox* roleCombo;	//下拉框 
};


#endif
