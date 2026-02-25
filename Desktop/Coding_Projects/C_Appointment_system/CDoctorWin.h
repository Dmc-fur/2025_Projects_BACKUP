#ifndef _CDOCTORWIN_H_
#define _CDOCTORWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CDoctorPasswordWin.h"
#include "CDoctorVisitQueryWin.h"

class CDoctorWin : public CWindow
{
public:
    CDoctorWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CDoctorWin();
    void UpdateWelcome();
    
    virtual MENU_INDEX doAction();
    
    
private:
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* dateLabel;
    CButton* personalCenterButton;  // 个人中心按钮
    CButton* visitQueryButton;     // 就诊信息查询按钮
    CButton* exitButton;
    
    CDoctorPasswordWin* DoctorPasswordWin;
    CDoctorVisitQueryWin* visitQuery; 
};

#endif
