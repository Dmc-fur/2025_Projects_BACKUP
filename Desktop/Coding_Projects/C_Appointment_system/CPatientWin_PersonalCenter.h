#ifndef _CPATIENTWIN_PERSONALCENTER_H_
#define _CPATIENTWIN_PERSONALCENTER_H_

#include "CWindow.h"
#include "CData.h"
#include "CPatientGetTicketWin.h"

class CPatientWin_PersonalCenter : public CWindow
{
public:
    CPatientWin_PersonalCenter(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CPatientWin_PersonalCenter();
    
    virtual MENU_INDEX doAction();
    
private:
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* dateLabel;
    CButton* infoCompleteButton;   // 信息完善按钮
    CButton* changePwdButton;     // 修改密码按钮
    CButton* backButton;          // 返回按钮
    
    void completeInfo();          // 信息完善函数
    void changePassword();        // 修改密码函数
};



#endif
