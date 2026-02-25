#ifndef _CPATIENTHISTORYWIN_H_
#define _CPATIENTHISTORYWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CAdminModifyPositionWin.h"

class CPatientHistoryWin : public CWindow
{
public:
    CPatientHistoryWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CPatientHistoryWin();
    
    virtual MENU_INDEX doAction();
    
private:
	list< vector<string> > data;	//因为要得到选择的数据，在这里把data设为了成员 
	int CheckDateRange(const string& startDate, const string& endDate, const string& checkDate);
    void loadUserData();
    int doModify(int index);
    
    string dateStr;
    
    CLabel* tipsLabel_1; 
    CLabel* tipsLabel_2;
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* searchLabel;
	CLabel* dateLabel;
    CButton* backButton;
    CButton* searchButton;
    CEdit* searchFromEdit;
    CEdit* searchToEdit;
    
    CButton* selectButton_01;
    CButton* selectButton_02;
    CButton* selectButton_03;
    
    void Test_For_data();
};

#endif
