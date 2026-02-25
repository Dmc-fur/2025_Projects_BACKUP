#ifndef _CPATIENTGETTICKETWIN_H_
#define _CPATIENTGETTICKETWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CComboBox.h"

class CPatientGetTicketWin : public CWindow
{
public:
    CPatientGetTicketWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CPatientGetTicketWin();
    
    virtual MENU_INDEX doAction();
    
private:
    void loadDepartments();
    void loadDoctorsByDept(int deptId);
    void loadAvailableDates(int doctorId);
    void loadAvailableTimes(int doctorId, const string& date);
    
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* dateLabel;
    
    CLabel* deptLabel;
    CButton* deptButton;
    CComboBox* deptCombo;
    
    CLabel* doctorLabel;
    CButton* doctorButton;
    CComboBox* doctorCombo;
    
    CLabel* dateLabel2;
    CButton* dateButton;
    CComboBox* dateCombo;
    
    CLabel* timeLabel;
    CButton* timeButton;
    CComboBox* timeCombo;
    
    CLabel* descLabel;
    CEdit* descEdit;
    
    CButton* confirmButton;
    CButton* cancelButton;
    
    vector<string> deptOptions;
    vector<string> doctorOptions;
    vector<string> dateOptions;
    vector<string> timeOptions;
    
    int selectedDeptId;
    int selectedDoctorId;
    string selectedDate;
    string selectedTime;
};

#endif
