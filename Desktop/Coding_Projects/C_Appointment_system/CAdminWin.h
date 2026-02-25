#ifndef _CADMINWIN_H_
#define _CADMINWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CAdminUserQueryWin.h"
#include "CAdminDoctorQueryWin.h"
#include "CAdmin_AddDoctorWin.h"
#include "CAdminDeptQueryWin.h"
#include "CAdminModifyDoctorWin.h" 
#include "CAppointment.h"

class CAdminWin : public CWindow
{
public:
    CAdminWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CAdminWin();
    
    virtual MENU_INDEX doAction();
    
private:
    CLabel* title;
    CLabel* welcomeLabel;       // 欢迎
    CLabel* dateLabel;          // 日期
    CButton* userQueryButton;   // 用户查询按钮
    CButton* doctorQueryButton; // 医生查询按钮
    CButton* deptQueryButton;   // 科室查询按钮
    CButton* doctorModifyButton;// 医生修改按钮
    CButton* doctorAddButton;   // 医生新增按钮
    CButton* exitButton;
    
    CAdminUserQueryWin* UserQuery;
    CAdminDoctorQueryWin* DoctorQuery;
    CAdmin_AddDoctorWin* AddDoctor;
    CAdminDeptQueryWin* deptQuery; 
    //CAdminModifyDoctorWin* ModifyDoctor;
};

#endif
