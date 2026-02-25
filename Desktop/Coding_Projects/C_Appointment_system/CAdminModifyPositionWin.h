#ifndef _CADMINMODIFYPOSITIONWIN_H_
#define _CADMINMODIFYPOSITIONWIN_H_

#include "CWindow.h"
#include "CComboBox.h"
#include "CData.h"

class CAdminModifyPositionWin : public CWindow
{
public:
    CAdminModifyPositionWin(int x, int y, int w, int h, CDoctor* doctor);
    ~CAdminModifyPositionWin();
    
    virtual MENU_INDEX doAction();
    string getSelectedPosition();
    
private:
    CDoctor* currentDoctor;
    CLabel* title;
    CLabel* currentPositionLabel;
    CLabel* newPositionLabel;
    CButton* positionButton;  // 按钮触发下拉框
    CButton* confirmButton;
    CButton* cancelButton;
    
    CComboBox* positionCombo;  // 下拉框作为成员变量
    vector<string> positionOptions;
    string selectedPosition;
};

#endif
