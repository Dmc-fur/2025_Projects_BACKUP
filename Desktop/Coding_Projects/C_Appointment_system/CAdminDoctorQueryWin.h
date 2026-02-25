#ifndef _CADMINDOCTORQUERYWIN_H_
#define _CADMINDOCTORQUERYWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CAdminModifyPositionWin.h"

class CAdminDoctorQueryWin : public CWindow
{
public:
    CAdminDoctorQueryWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CAdminDoctorQueryWin();
    
    virtual MENU_INDEX doAction();
    
private:
	list< vector<string> > data;	//因为要得到选择的数据，在这里把data设为了成员 
    void loadUserData();
    int doModify(int index);
    
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* dateLabel;
    CButton* backButton;
    CButton* searchButton;
    CEdit* searchEdit;
    
    CButton* selectButton_01;
    CButton* selectButton_02;
    CButton* selectButton_03;
    
    void Test_For_data();
};

#endif
