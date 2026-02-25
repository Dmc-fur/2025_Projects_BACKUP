#ifndef _CREGIST_H_
#define _CREGIST_H_

#include "CWindow.h"
#include "CButton.h"
#include "CEdit.h"
#include "CLabel.h"
#include "CData.h"

class CRegistWin : public CWindow
{
public:
    CRegistWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CRegistWin();
    
    virtual MENU_INDEX doAction();
    
private:
    CLabel* title;          // 注册界面标题
    CLabel* phoneLabel;     // 手机号标签
    CEdit* phoneEdit;       // 手机号输入框
    CLabel* phoneHint;      // 手机号提示
    CLabel* codeLabel;      // 验证码标签
    CEdit* codeEdit;        // 验证码输入框
    CButton* getCodeButton; // 获取验证码按钮
    CLabel* showCodeLabel;  // 显示验证码
    CButton* confirmButton; // 确定按钮
    CButton* backButton;    // 返回按钮
    
    string generateCode();  // 生成验证码函数
    string ThisPhone;
};

#endif
