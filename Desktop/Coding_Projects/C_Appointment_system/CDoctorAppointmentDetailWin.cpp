#include "CDoctorAppointmentDetailWin.h"
#include <string>
using namespace std;

CDoctorAppointmentDetailWin::CDoctorAppointmentDetailWin(int x, int y, int w, int h, CAppointment* appointment)
: CWindow(x, y, w, h), currentAppointment(appointment)
{
    // 创建控件
    title = new CLabel(20, 2, "就诊详情");
    phoneLabel = new CLabel(5, 5, "患者手机:");
    phoneValue = new CLabel(15, 5, appointment->getPatientPhone());
    descLabel = new CLabel(5, 8, "患者描述:");
    descValue = new CLabel(15, 8, appointment->getDescription());
    adviceLabel = new CLabel(5, 11, "诊断建议:");
    adviceEdit = new CEdit(15, 11, 20, 5, 30, 0, 3, "");
    confirmButton = new CButton(10, 17, 8, 3, "   确认");
    cancelButton = new CButton(30, 17, 8, 3, "   取消");
    
    // 添加控件
    addControl(title);
    addControl(phoneLabel);
    addControl(phoneValue);
    addControl(descLabel);
    addControl(descValue);
    addControl(adviceLabel);
    addControl(adviceEdit);
    addControl(confirmButton);
    addControl(cancelButton);
}

CDoctorAppointmentDetailWin::~CDoctorAppointmentDetailWin()
{
    delete title;
    delete phoneLabel;
    delete phoneValue;
    delete descLabel;
    delete descValue;
    delete adviceLabel;
    delete adviceEdit;
    delete confirmButton;
    delete cancelButton;
}

MENU_INDEX CDoctorAppointmentDetailWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 7: // 确认按钮
        {
            string advice = adviceEdit->getContent();
            if(advice.size()<2){
            	MessageBox(NULL, "请认真书写诊断意见，不得少于二字！", "错误", MB_OK | MB_ICONERROR);
            	//如果小于2字会造成文件读写错误，新的数据没法覆盖掉旧的数据。 
            	return STATUS_DOAGAGIN;
			}
			else
			{
				currentAppointment->setDoctorAdvice(advice);
	            currentAppointment->setStatus(APPOINTMENT_COMPLETED);
	            CData::updateAppointment();
	            MessageBox(NULL, "就诊信息已保存~", "提示", MB_OK | MB_ICONINFORMATION);
	            return MENU_DOCTOR;
			}
        }
            
        case 8: // 取消按钮
            return MENU_DOCTOR;
    }
    return STATUS_DOAGAGIN;
}
