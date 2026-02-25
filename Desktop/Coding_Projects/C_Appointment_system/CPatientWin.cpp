#include "CPatientWin.h"

#include "CAdminWin.h"

void CPatientWin::UpdateWelcome()
{
	if(CData::Selected_User == NULL)return;
	string welcomeText = "欢迎，";
	welcomeText += CData::Selected_User->getName();
	welcomeText += "，用户";
	welcomeLabel->setContent(welcomeText);
}

CPatientWin::CPatientWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
	string dateStr = getTodayDate();
	
    // 创建窗口标题
    title = new CLabel(17, 2, "用户主界面");
    welcomeLabel = new CLabel(1, 4, "欢迎，用户");
    dateLabel = new CLabel(30, 4, dateStr);
    
    // 创建按钮控件
	personalCenterButton = new CButton(5, 7, 8, 3, "   个人中心");
	getTicketButton = new CButton(5, 11, 8, 3, "   就诊时间预约");
	visitQueryButton = new CButton(5, 15, 8, 3, "   就诊取号");
	
	recordButton = new CButton(23, 7, 8, 3, "   就诊历史查询");
	exitButton = new CButton(23, 11, 8, 3, "   退出");
    
    // 添加控件到窗口
    addControl(title);
    addControl(personalCenterButton);
    addControl(getTicketButton);
    addControl(visitQueryButton);
    
    addControl(recordButton);
    addControl(exitButton);
    
    addControl(welcomeLabel);	// 6
    addControl(dateLabel);
    
}

CPatientWin::~CPatientWin()
{
    delete title;
    delete personalCenterButton;
    delete getTicketButton;
    delete visitQueryButton;
    delete recordButton;
    delete exitButton;
    delete welcomeLabel;
    delete dateLabel;
    delete getTicketWin;
	delete personalCenter;
}

MENU_INDEX CPatientWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 1: // 个人中心  记得加{}不然会被编译器禁止定义新变量 
        {
        	personalCenter = new CPatientWin_PersonalCenter(0, 0, 30, 25); 
		    personalCenter->showWindow();
		    personalCenter->winRun();
		    MENU_INDEX result = personalCenter->doAction();
		    UpdateWelcome();
		    return MENU_PATIENT;
		}
            
        case 2: // 预约 
		{
			if(getTicketWin!=NULL)delete getTicketWin;
			getTicketWin = new CPatientGetTicketWin(0, 0, 30, 32);
		    do{
		    	getTicketWin->showWindow();
		    	getTicketWin->winRun();
			}while(getTicketWin->doAction() == STATUS_DOAGAGIN);
		    return MENU_PATIENT;
		}
            
        case 3: // 就诊取号与取消 - CPatientVerifyWin
    	{
	    	if(verifyWin!=NULL)delete verifyWin;
	    	verifyWin = new CPatientVerifyWin(0, 0, 55, 27);
	        do{
		    	verifyWin->showWindow();
		    	verifyWin->winRun();
			}while(verifyWin->doAction() == STATUS_DOAGAGIN);
	        return MENU_PATIENT;
		}
            
        case 4: // 就诊信息,只显示APPOINTMENT_COMPLETED 
        	if(historyWin!=NULL)delete historyWin;
	    	historyWin = new CPatientHistoryWin(0, 0, 55, 27);
	        do{
		    	historyWin->showWindow();
		    	historyWin->winRun();
			}while(historyWin->doAction() == STATUS_DOAGAGIN);
	        return MENU_PATIENT;
            
        case 5: // 退出
            return MENU_EXIT;
            
    }
}


