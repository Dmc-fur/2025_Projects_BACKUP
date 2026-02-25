#ifndef _CDOCTORVISITQUERYWIN_H_
#define _CDOCTORVISITQUERYWIN_H_

#include "CWindow.h"
#include "CData.h"

class CDoctorVisitQueryWin : public CWindow
{
public:
    CDoctorVisitQueryWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CDoctorVisitQueryWin();
    
    virtual MENU_INDEX doAction();
    
private:
    void loadAppointmentData();  // 加载当日待就诊预约数据
    list<vector <string> > data;
    
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* dateLabel;
    CButton* backButton;
    CLabel* tipsLabel;
    
    CButton* selectButton_01;
    CButton* selectButton_02;
    CButton* selectButton_03;
    
    string currentDate;  // 当前日期
};

#endif
