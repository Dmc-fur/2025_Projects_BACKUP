#include "CDoctorWin.h"
#include <ctime>
#include <string>

void CDoctorWin::UpdateWelcome()
{
	if(CData::Selected_Doctor == NULL)return;
	
	string welcomeText = "欢迎，";
	welcomeText += CData::Selected_Doctor->getName();
	welcomeText += "，医生";
	ctrlArr[1]->setContent(welcomeText);
}

CDoctorWin::CDoctorWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
	string dateStr = getTodayDate();
	
    title = new CLabel(20, 2, "  医生主界面");
    welcomeLabel = new CLabel(1, 4, "欢迎，医生");
    dateLabel = new CLabel(30, 4, dateStr);
    
	personalCenterButton = new CButton(10, 7, 8, 3, "  修改密码");
	visitQueryButton = new CButton(10, 11, 8, 3, "  就诊信息查询");
	exitButton = new CButton(10, 15, 8, 3, "  退出");
    
    
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    addControl(personalCenterButton);
    addControl(visitQueryButton);
    addControl(exitButton);
}

CDoctorWin::~CDoctorWin()
{
    delete title;
    delete welcomeLabel;
    delete dateLabel;
    delete personalCenterButton;
    delete visitQueryButton;
    delete exitButton;
    
    delete DoctorPasswordWin;
    delete visitQuery;
}

MENU_INDEX CDoctorWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 3: // 修改密码 
        {
        	if(DoctorPasswordWin!=NULL)delete DoctorPasswordWin;
        	DoctorPasswordWin = new CDoctorPasswordWin();
        	do{
		    	DoctorPasswordWin->showWindow();
		    	DoctorPasswordWin->winRun();
			}while(DoctorPasswordWin->doAction() == STATUS_DOAGAGIN);
            return MENU_DOCTOR;
		}
            
        case 4: // 就诊信息查询
        {
        	if(visitQuery!=NULL)delete visitQuery;
	        visitQuery = new CDoctorVisitQueryWin(0,0,40,25);
	        do {
	            visitQuery->showWindow();
	            visitQuery->winRun();
	        } while(visitQuery->doAction() == STATUS_DOAGAGIN);
	        return MENU_DOCTOR;
        }
            
        case 5:
            return MENU_EXIT;
    }
}
