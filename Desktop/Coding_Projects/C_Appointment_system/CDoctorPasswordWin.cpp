#include "CDoctorPasswordWin.h"
#include "CData.h"

CDoctorPasswordWin::CDoctorPasswordWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    title = new CLabel(15, 2, "医生密码修改");
    
    // 医生ID输入
    idLabel = new CLabel(5, 5, "医生姓名:"+CData::Selected_Doctor->getName());
    gotoxy(13,5);	cout<<"ID:"<<CData::Selected_Doctor->getId();
    
    // 旧密码输入
    oldPwdLabel = new CLabel(5, 9, "旧密码:");
    oldPwdEdit = new CEdit(15, 9, 10, 3, 6, 1, 0, ""); // 密码模式
    
    // 新密码输入
    newPwdLabel = new CLabel(5, 13, "新密码:");
    newPwdEdit = new CEdit(15, 13, 10, 3, 6, 1, 0, ""); // 密码模式
    
    // 确认新密码
    confirmPwdLabel = new CLabel(5, 17, "确认密码:");
    confirmPwdEdit = new CEdit(15, 17, 10, 3, 6, 1, 0, ""); // 密码模式
    
    // 操作按钮
    confirmButton = new CButton(10, 21, 8, 3, "   确认");
    cancelButton = new CButton(25, 21, 8, 3, "   取消");
    
    // 添加控件到窗口
    addControl(title);
    addControl(idLabel);
    addControl(oldPwdLabel);
    addControl(oldPwdEdit);
    addControl(newPwdLabel);
    addControl(newPwdEdit);
    addControl(confirmPwdLabel);
    addControl(confirmPwdEdit);
    addControl(confirmButton); //8
    addControl(cancelButton); //9
}

CDoctorPasswordWin::~CDoctorPasswordWin()
{
    delete title;
    delete idLabel;
    delete oldPwdLabel;
    delete oldPwdEdit;
    delete newPwdLabel;
    delete newPwdEdit;
    delete confirmPwdLabel;
    delete confirmPwdEdit;
    delete confirmButton;
    delete cancelButton;
}

MENU_INDEX CDoctorPasswordWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 8: // 确认按钮
        {
            string oldPwd = oldPwdEdit->getContent();
            string newPwd = newPwdEdit->getContent();
            string confirmPwd = confirmPwdEdit->getContent();
            
            // 验证输入
            if(oldPwd.empty() || newPwd.empty() || confirmPwd.empty()) {
                MessageBox(NULL, "请填写完整信息", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 查找医生
            CDoctor* doctor = CData::Selected_Doctor;
            
            // 验证旧密码
            if(doctor->getPwd() != oldPwd) {
                MessageBox(NULL, "旧密码不正确", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 验证新密码长度
            if(newPwd.length() != 6) {
                MessageBox(NULL, "密码必须为6位", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 验证新密码和确认密码是否一致
            if(newPwd != confirmPwd) {
                MessageBox(NULL, "新密码和确认密码不一致", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 验证新密码是否与原密码相同
            if(newPwd == oldPwd) {
                MessageBox(NULL, "新密码不能与原密码相同", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 更新密码
            doctor->setPwd(newPwd);
            CData::updateDoctor();
            
            MessageBox(NULL, "密码修改成功", "提示", MB_OK | MB_ICONINFORMATION);
            return MENU_DOCTOR;
        }
            
        case 9: // 取消按钮
            return MENU_DOCTOR;
    }
    return MENU_DOCTOR;
}
