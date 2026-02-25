#ifndef _CADMIN_ADDDOCTORWIN_H_
#define _CADMIN_ADDDOCTORWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CComboBox.h"

class CAdmin_AddDoctorWin : public CWindow
{
public:
    CAdmin_AddDoctorWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CAdmin_AddDoctorWin();
    
    virtual MENU_INDEX doAction();
    
private:
    CLabel* title;
    CLabel* idLabel;
    CLabel* idForAdd_Label;
    CLabel* nameLabel;
    CEdit* nameEdit;
    CLabel* pwdLabel;
    CEdit* pwdEdit;
    CLabel* deptLabel;
    CButton* deptButton;
    CLabel* positionLabel;
    CButton* positionButton;
    CLabel* infoLabel;
    CEdit* infoEdit;
    CButton* confirmButton;
    CButton* cancelButton;
    
    CComboBox* deptCombo;
    CComboBox* positionCombo;
    
    vector<string> deptOptions;
    vector<string> positionOptions;
    
    int selectedDeptId;
    string selectedPosition;
};

#endif
