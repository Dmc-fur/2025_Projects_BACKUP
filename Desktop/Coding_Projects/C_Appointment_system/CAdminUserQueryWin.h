#ifndef _CADMINUSERQUERYWIN_H_
#define _CADMINUSERQUERYWIN_H_

#include "CWindow.h"
#include "CData.h"

class CAdminUserQueryWin : public CWindow
{
public:
    CAdminUserQueryWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CAdminUserQueryWin();
    
    virtual MENU_INDEX doAction();
    
private:
    void loadUserData();  // 加载用户数据到表格
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* dateLabel;
    CButton* backButton;
    CButton* searchButton;
    CEdit* searchEdit;
};

#endif
