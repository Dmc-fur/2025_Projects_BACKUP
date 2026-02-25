#ifndef _CPATIENTWIN_H_
#define _CPATIENTWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CPatientWin_PersonalCenter.h"
#include "CPatientVerifyWin.h" 
#include "CPatientHistoryWin.h"

class CPatientWin : public CWindow
{
public:
    CPatientWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CPatientWin();
    
    void UpdateWelcome();
    
    virtual MENU_INDEX doAction();
    
private:
    CLabel* title;
    CLabel* welcomeLabel;       // 欢迎
    CLabel* dateLabel;          // 日期
    CButton* personalCenterButton;   // 用户查询按钮
    CButton* getTicketButton;	//取号
	CButton* visitQueryButton;	//预约管理
	CButton* recordButton;	//就诊信息
    CButton* exitButton;
    
    CPatientWin_PersonalCenter* personalCenter;
	CPatientGetTicketWin* getTicketWin;
	CPatientVerifyWin* verifyWin;
	CPatientHistoryWin* historyWin;
};

#endif
