#include "CAdmin_AddDoctorWin.h"
#include <sstream>
#include <cstdlib>

using namespace std;

CAdmin_AddDoctorWin::CAdmin_AddDoctorWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    // 初始化科室选项 (ID和名称对应)
    deptOptions.push_back("     1 - 内科     ");
    deptOptions.push_back("     2 - 外科     ");
    deptOptions.push_back("     3 - 儿科     ");
    deptOptions.push_back("     4 - 妇产科     ");
    deptOptions.push_back("     5 - 眼科     ");
    
    positionOptions.push_back("     主任医师     ");
    positionOptions.push_back("    副主任医师     ");
    positionOptions.push_back("     主治医师     ");
    positionOptions.push_back("     住院医师     ");
    positionOptions.push_back("     实习医师     ");
    
    // 创建控件
    title = new CLabel(15, 2, "新增医生信息");
    idLabel = new CLabel(5, 5, "医生ID:");
    
    int id_num = CData::doctorList.size() + 1001;
    char str[20];	sprintf(str,"%d",id_num);
    idForAdd_Label = new CLabel(15, 5, (string)str );
    
    nameLabel = new CLabel(5, 8, "姓名:");
    nameEdit = new CEdit(15, 8, 10, 3, 20, 0, 3, "");
    pwdLabel = new CLabel(5, 11, "密码:");
    pwdEdit = new CEdit(15, 11, 10, 3, 6, 1, 0, "123456");
    deptLabel = new CLabel(5, 14, "科室:");
    deptButton = new CButton(18, 13, 12, 3, "  请选择科室");
    positionLabel = new CLabel(5, 17, "职位:");
    positionButton = new CButton(18, 16, 12, 3, "  请选择职位");
    infoLabel = new CLabel(5, 20, "简介:");
    infoEdit = new CEdit(15, 20, 20, 3, 20, 0, 3, "");
    confirmButton = new CButton(8, 23, 8, 3, "     确认");
    cancelButton = new CButton(27, 23, 8, 3, "     取消");
    
    // 添加控件到窗口
    addControl(title);
    addControl(idLabel);
    addControl(idForAdd_Label);
    addControl(nameLabel);
    addControl(nameEdit);
    addControl(pwdLabel);
    addControl(pwdEdit);
    addControl(deptLabel);
    addControl(deptButton);	// 8
    addControl(positionLabel);
    addControl(positionButton);	//10
    addControl(infoLabel);
    addControl(infoEdit);
    addControl(confirmButton);	//13
    addControl(cancelButton);
    
    // 初始化下拉框
    deptCombo = new CComboBox(18, 13, 12, 3, deptOptions);
    positionCombo = new CComboBox(18, 16, 12, 3, positionOptions);
    
    selectedDeptId = -1;
    selectedPosition = "";
}

CAdmin_AddDoctorWin::~CAdmin_AddDoctorWin()
{
    delete title;
    delete idLabel;
    delete idForAdd_Label;
    delete nameLabel;
    delete nameEdit;
    delete pwdLabel;
    delete pwdEdit;
    delete deptLabel;
    delete deptButton;
    delete positionLabel;
    delete positionButton;
    delete infoLabel;
    delete infoEdit;
    delete confirmButton;
    delete cancelButton;
    delete deptCombo;
    delete positionCombo;
}

MENU_INDEX CAdmin_AddDoctorWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 8: // 科室选择按钮
        {
            deptCombo->showWindow();
            deptCombo->winRun();
            
            string selectedDept = deptCombo->getSelectedText();
            if (!selectedDept.empty()) {
                deptButton->setContent("  " + selectedDept);
                deptButton->show();
                
                // 提取科室ID
                selectedDeptId = atoi(selectedDept.c_str());
            }
            
            return STATUS_DOAGAGIN;
        }
            
        case 10: // 职位选择按钮
        {
            positionCombo->showWindow();
            positionCombo->winRun();
            
            //为了保持美观，在 Position 下拉框前后加了空格，但这造成了读取问题。这里选择对读取的字符串进行操作以解决 
            selectedPosition = positionCombo->getSelectedText();
            selectedPosition = selectedPosition.substr( selectedPosition.find_first_not_of(" ") );	//去掉前缀空格 
            selectedPosition.erase(selectedPosition.size() - 5);	//去掉后缀的五个空格
            
            if (!selectedPosition.empty()) {
                positionButton->setContent("  " + selectedPosition);
                positionButton->show();
            }
            
            return STATUS_DOAGAGIN;
        }
            
        case 13: // 确认按钮
        {
            string idStr = idForAdd_Label->getContent();
            string name = nameEdit->getContent();
            string pwd = pwdEdit->getContent();
            string info = infoEdit->getContent();
            
            // 验证输入
            if (idStr.empty() || name.empty() || pwd.empty() || 
                selectedDeptId == -1 || selectedPosition.empty()) 
			{
                addTip("输入信息不完整，请重新输入！");
                return STATUS_DOAGAGIN;
            }
            else if(info.size()==0) 
            {
            	addTip("简介未填写！");
                return STATUS_DOAGAGIN;
			}
            
            int id = atoi(idStr.c_str());
            // 创建新医生并添加到系统
            CDoctor* newDoctor = new CDoctor(id, name, pwd, selectedDeptId, selectedPosition, info);
        	
			gotoxy(0,y+1) ; CData::addDoctor(newDoctor);
			//	CData::doctorList.push_back(newDoctor);
            
            addTip("医生添加成功，即将返回");
            return MENU_ADMIN;
        }
            
        case 14: // 取消按钮
            return MENU_ADMIN;
    }
    return MENU_ADMIN;
}


