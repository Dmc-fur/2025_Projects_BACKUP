#ifndef _CADMINMODIFYDOCTORWIN_H_
#define _CADMINMODIFYDOCTORWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CComboBox.h"
#include "CLabel.h"
#include "CEdit.h"
#include "CButton.h"

class CAdminModifyDoctorWin : public CWindow
{
public:
    CAdminModifyDoctorWin(int x, int y, int w, int h);
    ~CAdminModifyDoctorWin();
    
    virtual MENU_INDEX doAction();
    
private:
    void loadDoctorData();
    void saveDoctorData();
    bool validateDoctorID(const std::string& id);
    
    CDoctor* currentDoctor;
    
    // 控件
    CLabel* title;
    CLabel* idLabel;
    CEdit* idEdit;
    CLabel* nameLabel;
    CEdit* nameEdit;
    CLabel* deptLabel;
    CButton* deptButton;
    CLabel* positionLabel;
    CButton* positionButton;
    CLabel* infoLabel;
    CEdit* infoEdit;
    CButton* searchButton;
    CButton* confirmButton;
    CButton* cancelButton;
    
    // 下拉框
    CComboBox* deptCombo;
    CComboBox* positionCombo;
    
    // 选项数据
    std::vector<std::string> deptOptions;
    std::vector<std::string> positionOptions;
    
    int selectedDeptId;
    std::string selectedPosition;
};

#endif
