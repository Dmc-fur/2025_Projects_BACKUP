#include "CRegistWin.h"
#include <string>
#include <map>
using namespace std;

CRegistWin::CRegistWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    // 创建控件
    title = new CLabel(20, 2, "注册界面");
    phoneLabel = new CLabel(5, 5, "手机号：");
    phoneEdit = new CEdit(15, 5, 12, 3, 11, 0, 0, ""); // 只允许数字输入
    phoneHint = new CLabel(15, 8, "请输入11位手机号");
    codeLabel = new CLabel(5, 11, "验证码：");
    codeEdit = new CEdit(15, 11, 6, 3, 6, 0, 0, "");    // 验证码输入框
    getCodeButton = new CButton(30, 10, 8, 3, "获取验证码");
    showCodeLabel = new CLabel(15, 14, "");             // 初始为空
    confirmButton = new CButton(10, 17, 5, 3, "  确定");
    backButton = new CButton(30, 17, 5, 3, "  返回");
    
    
    // 添加控件到窗口
    addControl(title);
    addControl(phoneLabel);
    addControl(phoneEdit);
    addControl(phoneHint);
    addControl(codeLabel);
    addControl(codeEdit);
    addControl(getCodeButton);
    addControl(showCodeLabel);
    addControl(confirmButton);
    addControl(backButton);
}

CRegistWin::~CRegistWin()
{
    delete title;
    delete phoneLabel;
    delete phoneEdit;
    delete phoneHint;
    delete codeLabel;
    delete codeEdit;
    delete getCodeButton;
    delete showCodeLabel;
    delete confirmButton;
    delete backButton;
}

string CRegistWin::generateCode()
{
    // 生成6位随机验证码
    string code;
    for(int i = 0; i < 6; i++) {
        code += '0' + rand() % 10;
    }
    return code;
}

MENU_INDEX CRegistWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 6: // 获取验证码按钮
        {
            string phone = phoneEdit->getContent();
            if(phone.length() != 11) {
                MessageBox(NULL, "请输入11位手机号", "提示", MB_OK | MB_ICONINFORMATION);
                return MENU_REGIST;
            }
            else if(phone[0]!='1'){
            	MessageBox(NULL, "手机号需以1开头，请输入1开头的手机号！\n当前输入框已为您清除", "提示", MB_OK | MB_ICONINFORMATION);
                phoneEdit->setContent("") ;
				return MENU_REGIST;
			}
            
            // 检查手机号是否已存在
            map<string, CPatient*>::iterator it = CData::userMap.find(phone);
            if(it != CData::userMap.end()) {
                MessageBox(NULL, "手机号已存在", "错误", MB_OK | MB_ICONINFORMATION);
                return MENU_REGIST;
            }
            
            ThisPhone = phone;
            // 生成并显示验证码
            string code = generateCode();
            string showcode = "验证码："+code;
            showCodeLabel->setContent(showcode);
            showCodeLabel->show();
            return MENU_REGIST;
        }
            
        case 8: // 确定按钮
        {
            string phone = phoneEdit->getContent();
            string inputCode = codeEdit->getContent();
            string realCode = showCodeLabel->getContent();
            
            if(phone.size()<11 || inputCode.size()<6)
			{
                MessageBox(NULL, "请填写完整信息", "提示", MB_OK | MB_ICONINFORMATION);
                return MENU_REGIST;
            }
        	else if(realCode.find(inputCode) == std::string::npos || ThisPhone != phone)
			{
                MessageBox(NULL, "验证码与当前手机号不匹配，请重新申请验证码", "错误", MB_OK | MB_ICONINFORMATION);
                return MENU_REGIST;
            }
            else	//注册成功 
            {
	            gotoxy(0,h+2);
	            cout<<"注册成功，数据写入中..."<<endl;
	            CPatient* newuser = new CPatient(phone,"123456","姓名待写入","XXXXXXXXXXXXXXXXXX");
	            CData::addUser(newuser);
	            cout<<"数据写入完毕，部分数据已设为默认值，初始密码123456，请及时修改。"<<endl;
	            system("pause");
	            return MENU_LOGIN;
			}
        }
            
        case 9: // 返回按钮
            return MENU_WELCOME;
    }
    return MENU_REGIST;
}
