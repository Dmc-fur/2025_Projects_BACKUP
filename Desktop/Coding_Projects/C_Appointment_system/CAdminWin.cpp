#include "CAdminWin.h"

CAdminWin::CAdminWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
	string welcomeText = "欢迎，";
	welcomeText += CData::ADMIN_NAME;
	welcomeText += "，管理员";
	string dateStr = getTodayDate();
	
    // 创建窗口标题
    title = new CLabel(17, 2, "管理员主界面");
    welcomeLabel = new CLabel(1, 4, welcomeText);
    dateLabel = new CLabel(30, 4, dateStr);
    
    // 创建按钮控件
	userQueryButton = new CButton(5, 7, 8, 3, "   用户查询");
	doctorQueryButton = new CButton(5, 11, 8, 3, "   医生查询");
	deptQueryButton = new CButton(5, 15, 8, 3, "   科室查询");
	
	doctorModifyButton = new CButton(23, 7, 8, 3, "   医生新增");
	doctorAddButton = new CButton(23, 11, 8, 3, "   医生新增");
	exitButton = new CButton(23, 15, 8, 3, "   退出系统");
    
    // 添加控件到窗口
    addControl(title);
    addControl(userQueryButton);
    addControl(doctorQueryButton);
    addControl(deptQueryButton);
    
    addControl(doctorModifyButton);
    //addControl(doctorAddButton);
    addControl(exitButton);
    
    addControl(welcomeLabel);
    addControl(dateLabel);
    
    UserQuery = new CAdminUserQueryWin(0,0,30,25);
    DoctorQuery = new CAdminDoctorQueryWin(0,0,50,25);
    AddDoctor = new CAdmin_AddDoctorWin(0,0,30,30);
    deptQuery = new CAdminDeptQueryWin(0,0,30,25);
    //ModifyDoctor = new CAdminModifyDoctorWin(0,0,30,25);
}

CAdminWin::~CAdminWin()
{
    delete title;
    delete userQueryButton;
    delete doctorQueryButton;
    delete deptQueryButton;
    delete doctorModifyButton;
    delete doctorAddButton;
    delete exitButton;
    delete UserQuery;
    delete DoctorQuery;
    delete deptQuery;
}

MENU_INDEX CAdminWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 1: // 用户查询
        {
            do{
            	UserQuery->showWindow();
				UserQuery->winRun();
			}while(UserQuery->doAction() == MENU_AdminUserQuery);
			
            return MENU_ADMIN;
		}
            
        case 2: // 医生查询
            do{
            	DoctorQuery->showWindow();
				DoctorQuery->winRun();
			}while(DoctorQuery->doAction() == MENU_AdminDoctorQuery);
            return MENU_ADMIN; 
            
        case 3: // 科室查询
	        do{
	        	deptQuery->showWindow();
			    deptQuery->winRun();
			}while(deptQuery->doAction() == STATUS_DOAGAGIN);
		    return MENU_ADMIN;
            
//        case 4: // 医生修改 ModifyDoctor
//            do{
//	        	ModifyDoctor->showWindow();
//			    ModifyDoctor->winRun();
//			}while(ModifyDoctor->doAction() == STATUS_DOAGAGIN);
//		    return MENU_ADMIN;
            
        case 4: // 医生新增
            do{
            	AddDoctor->showWindow();
				AddDoctor->winRun();
			}while(AddDoctor->doAction() == STATUS_DOAGAGIN);
            return MENU_ADMIN;
            
        case 5: // 退出
            return MENU_EXIT;
    }
}
