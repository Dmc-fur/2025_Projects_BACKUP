#ifndef _CDOCTORAPPOINTMENTDETAILWIN_H_
#define _CDOCTORAPPOINTMENTDETAILWIN_H_

#include "CWindow.h"
#include "CData.h"

class CDoctorAppointmentDetailWin : public CWindow
{
public:
    CDoctorAppointmentDetailWin(int x, int y, int w, int h, CAppointment* appointment);
    ~CDoctorAppointmentDetailWin();
    
    virtual MENU_INDEX doAction();
    
private:
    CAppointment* currentAppointment;
    
    CLabel* title;
    CLabel* phoneLabel;
    CLabel* phoneValue;
    CLabel* descLabel;
    CLabel* descValue;
    CLabel* adviceLabel;
    CEdit* adviceEdit;
    CButton* confirmButton;
    CButton* cancelButton;
};

#endif
