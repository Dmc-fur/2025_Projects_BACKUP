#include "CPatientWin_PersonalCenter.h"
#include "CPatientWin.h"

using namespace std;

CPatientWin_PersonalCenter::CPatientWin_PersonalCenter(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    string dateStr = getTodayDate();
    
    // 创建控件
    title = new CLabel(17, 2, "个人中心");
    welcomeLabel = new CLabel(1, 4, "欢迎，"+CData::Selected_User->getName()+"，用户");	
    dateLabel = new CLabel(30, 4, dateStr);
    
    infoCompleteButton = new CButton(10, 7, 10, 3, "   信息完善");
    changePwdButton = new CButton(10, 12, 10, 3, "   修改密码");
    backButton = new CButton(10, 17, 10, 3, "     返回");
    
    // 添加控件到窗口
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    addControl(infoCompleteButton);
    addControl(changePwdButton);
    addControl(backButton);
}

CPatientWin_PersonalCenter::~CPatientWin_PersonalCenter()
{
    delete title;
    delete welcomeLabel;
    delete dateLabel;
    delete infoCompleteButton;
    delete changePwdButton;
    delete backButton;
}

MENU_INDEX CPatientWin_PersonalCenter::doAction()
{
    switch(this->ctrlIndex)
    {
        case 3: // 信息完善
            completeInfo();
            return MENU_PATIENT;
            
        case 4: // 修改密码
            changePassword();
            return MENU_PATIENT;
            
        case 5: // 返回
            return MENU_PATIENT;
    }
    return MENU_PATIENT;
}



void CPatientWin_PersonalCenter::completeInfo()
{
    if(CData::Selected_User == NULL) return;
    
    // 创建信息完善窗口
    CWindow infoWindow(0, 0, 30, 25);
    CLabel* title = new CLabel(15, 2, "信息完善");
    CLabel* phoneLabel = new CLabel(5, 5, "手机号:");
    CLabel* phoneValue = new CLabel(15, 5, CData::Selected_User->getPhoneNumber());
    CLabel* nameLabel = new CLabel(5, 8, "姓名:");
    CEdit* nameEdit = new CEdit(15, 8, 20, 3, 20, 0, 3, "");
    CLabel* idLabel = new CLabel(5, 11, "身份证号:");
    CEdit* idEdit = new CEdit(15, 11, 20, 3, 18, 0, 2, "");
    CButton* confirmButton = new CButton(10, 14, 6, 3, "   确认");
    CButton* cancelButton = new CButton(25, 14, 6, 3, "   取消");
    
    infoWindow.addControl(title);
    infoWindow.addControl(phoneLabel);
    infoWindow.addControl(phoneValue);
    infoWindow.addControl(nameLabel);
    infoWindow.addControl(nameEdit);	// 4
    infoWindow.addControl(idLabel);
    infoWindow.addControl(idEdit);		// 6
    infoWindow.addControl(confirmButton);
    infoWindow.addControl(cancelButton);
    
    infoWindow.showWindow();
    infoWindow.winRun();
    
    if(infoWindow.getctrlIndex() == 7) // 确认按钮
    {
        string newName = nameEdit->getContent();
        string newId = idEdit->getContent();
        
//        gotoxy(0,27);
//		cout<<newName<<"  "<<newId<<endl;
//		system("pause");
        
        if(newName.length() < 4 || newName.length() > 20) // 验证姓名长度(2-10个汉字)  每个汉字占2字节
        {
            MessageBox(NULL, newName.c_str(), "姓名长度应为2-10个汉字。当前姓名：", MB_OK | MB_ICONERROR);
            completeInfo();
            return ;
        }
        else if(newId.length() != 18)// 验证身份证号长度
        {
            MessageBox(NULL, newId.c_str(),"身份证号必须为18位。当前身份证：",  MB_OK | MB_ICONERROR);
            completeInfo();
            return;
        }
        
        // 身份证号是否已存在(除了自己)
        map<string, CPatient*>::iterator it;
        for(it = CData::userMap.begin(); it != CData::userMap.end(); ++it)
        {
            if(it->second != CData::Selected_User && it->second->getIdentity() == newId)
            {
                MessageBox(NULL, "该身份证号已被其他用户使用", "错误", MB_OK | MB_ICONERROR);
                completeInfo();
                return;
            }
        }
        
        // 更新信息
        CData::Selected_User->setName(newName);
        CData::Selected_User->setIdentity(newId);
        CData::updateUser();
        
        gotoxy(0,27);
        cout<<"信息更新成功. 姓名："<< CData::Selected_User->getName() <<"  身份证："<< CData::Selected_User->getIdentity()<<endl;
        system("pause");
    }
}



void CPatientWin_PersonalCenter::changePassword()
{
    if(CData::Selected_User == NULL) return;
    
    // 创建修改密码窗口
    CWindow pwdWindow(0, 0, 30, 25);
    CLabel* title = new CLabel(15, 2, "修改密码");
    CLabel* phoneLabel = new CLabel(5, 5, "手机号:");
    CLabel* phoneValue = new CLabel(15, 5, CData::Selected_User->getPhoneNumber());
    CLabel* oldPwdLabel = new CLabel(5, 8, "原密码:");
    CEdit* oldPwdEdit = new CEdit(15, 8, 10, 3, 6, 1, 0, "");
    CLabel* newPwdLabel = new CLabel(5, 11, "新密码:");
    CEdit* newPwdEdit = new CEdit(15, 11, 10, 3, 6, 1, 0, "");
    CLabel* confirmPwdLabel = new CLabel(5, 14, "确认密码:");
    CEdit* confirmPwdEdit = new CEdit(15, 14, 10, 3, 6, 1, 0, "");
    CButton* confirmButton = new CButton(10, 17, 6, 3, "   确认");
    CButton* cancelButton = new CButton(25, 17, 6, 3, "   取消");
    
    pwdWindow.addControl(title);
    pwdWindow.addControl(phoneLabel);
    pwdWindow.addControl(phoneValue);
    pwdWindow.addControl(oldPwdLabel);
    pwdWindow.addControl(oldPwdEdit);
    pwdWindow.addControl(newPwdLabel);
    pwdWindow.addControl(newPwdEdit);
    pwdWindow.addControl(confirmPwdLabel);
    pwdWindow.addControl(confirmPwdEdit);
    pwdWindow.addControl(confirmButton);
    pwdWindow.addControl(cancelButton);
    
    pwdWindow.showWindow();
    pwdWindow.winRun();
    
    if(pwdWindow.getctrlIndex() == 9) // 确认按钮
    {
        string oldPwd = oldPwdEdit->getContent();
        string newPwd = newPwdEdit->getContent();
        string confirmPwd = confirmPwdEdit->getContent();
        
        // 验证原密码
        if(oldPwd != CData::Selected_User->getPwd())
        {
            MessageBox(NULL, "原密码不正确", "错误", MB_OK | MB_ICONERROR);
            changePassword();
            return;
        }
        
        // 验证新密码长度
        if(newPwd.length() != 6)
        {
            MessageBox(NULL, "密码必须为6位数字", "错误", MB_OK | MB_ICONERROR);
            changePassword();
            return;
        }
        
        // 验证新密码和确认密码是否一致
        if(newPwd != confirmPwd)
        {
            MessageBox(NULL, "新密码和确认密码不一致", "错误", MB_OK | MB_ICONERROR);
            changePassword();
            return;
        }
        
        // 验证新密码是否与原密码相同
        if(newPwd == oldPwd)
        {
            MessageBox(NULL, "新密码不能与原密码相同", "错误", MB_OK | MB_ICONERROR);
            changePassword();
            return;
        }
        
        // 更新密码
        CData::Selected_User->setPwd(newPwd);
        CData::updateUser();
        
        MessageBox(NULL, "密码修改成功", "提示", MB_OK | MB_ICONINFORMATION);
    }
}
