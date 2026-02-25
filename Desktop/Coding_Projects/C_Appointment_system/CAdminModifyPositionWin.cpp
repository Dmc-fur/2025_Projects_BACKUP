#include "CAdminModifyPositionWin.h"

CAdminModifyPositionWin::CAdminModifyPositionWin(int x, int y, int w, int h, CDoctor* doctor)
: CWindow(x, y, w, h)
{
	currentDoctor = doctor;
	positionCombo = NULL;
	selectedPosition = "";
	
    // 定义可能的职位选项
    positionOptions.push_back("主任医师");
    positionOptions.push_back("副主任医师");
    positionOptions.push_back("主治医师");
    positionOptions.push_back("住院医师");
    positionOptions.push_back("实习医师");
    
    // 创建控件
    title = new CLabel(x+15, y+3, "修改医生职位");
    currentPositionLabel = new CLabel(x+5, y+5, "当前职位:");
    
    // 显示当前职位
    CLabel* currentPositionValue = new CLabel(x+15, y+5, doctor->getPosition());
    
    newPositionLabel = new CLabel(x+5, y+8, "新职位:");
    positionButton = new CButton(x+15, y+8, 15, 3, "点击选择职位");
    
    confirmButton = new CButton(x+10, y+15, 8, 3, "   确认");
    cancelButton = new CButton(x+32, y+15, 8, 3, "   取消");
    
    // 添加控件到窗口
    addControl(title);
    addControl(currentPositionLabel);
    addControl(currentPositionValue);
    addControl(newPositionLabel);
    addControl(positionButton);
    addControl(confirmButton);
    addControl(cancelButton);
    
    positionCombo = new CComboBox(x+15, y+7, 15, 3, positionOptions);
}

CAdminModifyPositionWin::~CAdminModifyPositionWin()
{
    delete title;
    delete currentPositionLabel;
    delete newPositionLabel;
    delete positionButton;
    delete confirmButton;
    delete cancelButton;
    delete positionCombo;
}

MENU_INDEX CAdminModifyPositionWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 4: // 职位选择按钮
        {
            // 创建下拉框窗口
            positionCombo->showWindow();
            positionCombo->winRun();
            
            // 获取选择结果
            selectedPosition = positionCombo->getSelectedText();
            if (!selectedPosition.empty()) {
                positionButton->setContent("  " + selectedPosition);
                positionButton->show();
            }
			
        	return STATUS_DOAGAGIN;
        }
            
        case 5: // 确认按钮
            return STATUS_GOON;
            
        case 6: // 取消按钮
            return STATUS_GOBACK;
    }
    return MENU_EXIT;
}

string CAdminModifyPositionWin::getSelectedPosition()
{
    return selectedPosition;
}
