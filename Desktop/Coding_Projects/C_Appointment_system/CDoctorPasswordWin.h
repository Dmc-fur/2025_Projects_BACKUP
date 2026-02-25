#ifndef _CDOCTORPASSWORDWIN_H_
#define _CDOCTORPASSWORDWIN_H_

#include "CWindow.h"
#include "CData.h"

class CDoctorPasswordWin : public CWindow
{
public:
    CDoctorPasswordWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CDoctorPasswordWin();
    
    virtual MENU_INDEX doAction();
    
private:
    CLabel* title;
    CLabel* idLabel;
    CEdit* idEdit;
    CLabel* oldPwdLabel;
    CEdit* oldPwdEdit;
    CLabel* newPwdLabel;
    CEdit* newPwdEdit;
    CLabel* confirmPwdLabel;
    CEdit* confirmPwdEdit;
    CButton* confirmButton;
    CButton* cancelButton;
};

#endif
