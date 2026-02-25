#include "CAdminModifyDoctorWin.h"
#include "CData.h"
#include <cctype> // for isdigit()
#include <sstream>
#include <cstdio> // for sprintf

CAdminModifyDoctorWin::CAdminModifyDoctorWin(int x, int y, int w, int h)
: CWindow(x, y, w, h), currentDoctor(NULL), selectedDeptId(-1)
{
    // 初始化科室选项 (与文档11中一致)
    deptOptions.push_back("     1 - 内科     ");
    deptOptions.push_back("     2 - 外科     ");
    deptOptions.push_back("     3 - 儿科     ");
    deptOptions.push_back("     4 - 妇产科     ");
    deptOptions.push_back("     5 - 眼科     ");
    
    // 初始化职位选项 (与文档11中一致)
    positionOptions.push_back("     主任医师     ");
    positionOptions.push_back("    副主任医师     ");
    positionOptions.push_back("     主治医师     ");
    positionOptions.push_back("     住院医师     ");
    positionOptions.push_back("     实习医师     ");
    
    // 创建控件
    title = new CLabel(15, 2, "医生信息修改");
    
    // 医生ID输入
    idLabel = new CLabel(5, 5, "医生ID:");
    idEdit = new CEdit(15, 5, 10, 3, 10, 0, 0, ""); // 只允许数字输入
    
    // 搜索按钮
    searchButton = new CButton(30, 5, 8, 3, "   搜索");
    
    // 医生姓名编辑
    nameLabel = new CLabel(5, 9, "姓名:");
    nameEdit = new CEdit(15, 9, 10, 3, 20, 0, 3, ""); // 允许中文字符
    
    // 科室选择
    deptLabel = new CLabel(5, 13, "科室:");
    deptButton = new CButton(15, 13, 15, 3, "     请选择科室     ");
    
    // 职位选择
    positionLabel = new CLabel(5, 17, "职位:");
    positionButton = new CButton(15, 17, 15, 3, "     请选择职位     ");
    
    // 医生简介
    infoLabel = new CLabel(5, 21, "简介:");
    infoEdit = new CEdit(15, 21, 20, 3, 100, 0, 3, ""); // 允许长文本
    
    // 操作按钮
    confirmButton = new CButton(10, 25, 8, 3, "   确认");
    cancelButton = new CButton(30, 25, 8, 3, "   取消");
    
    // 添加控件到窗口
    addControl(title);
    addControl(idLabel);
    addControl(idEdit);
    addControl(searchButton);  // 3
    addControl(nameLabel);
    addControl(nameEdit);
    addControl(deptLabel);
    addControl(deptButton);    // 7
    addControl(positionLabel);
    addControl(positionButton); // 9
    addControl(infoLabel);
    addControl(infoEdit);
    addControl(confirmButton); // 12
    addControl(cancelButton);
    
    // 初始化下拉框
    deptCombo = new CComboBox(15, 13, 15, 3, deptOptions);
    positionCombo = new CComboBox(15, 17, 15, 3, positionOptions);
}

CAdminModifyDoctorWin::~CAdminModifyDoctorWin()
{
    // 释放所有控件资源
    delete title;
    delete idLabel;
    delete idEdit;
    delete searchButton;
    delete nameLabel;
    delete nameEdit;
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

bool CAdminModifyDoctorWin::validateDoctorID(const std::string& id)
{
    // 医生ID格式为纯数字，如1001
    if(id.empty()) return false;
    for(int i = 0; i < (int)id.length(); i++) {
        if(!isdigit(id[i])) return false;
    }
    return true;
}

void CAdminModifyDoctorWin::loadDoctorData()
{
    if(currentDoctor == NULL) return;
    
    // 加载医生数据到控件
    char idStr[10];
    sprintf(idStr, "%d", currentDoctor->getId());
    idEdit->setContent(idStr);
    
    nameEdit->setContent(currentDoctor->getName());
    
    // 设置科室
    selectedDeptId = currentDoctor->getDepartmentId();
    for(int i = 0; i < (int)deptOptions.size(); i++) {
        char deptIdStr[10];
        sprintf(deptIdStr, "%d", selectedDeptId);
        if(deptOptions[i].find(deptIdStr) != std::string::npos) {
            deptButton->setContent(deptOptions[i]);
            break;
        }
    }
    
    // 设置职位
    selectedPosition = currentDoctor->getPosition();
    positionButton->setContent("  " + selectedPosition);
    
    // 设置简介
    infoEdit->setContent(currentDoctor->getInfo());
}

void CAdminModifyDoctorWin::saveDoctorData()
{
    if(currentDoctor == NULL) return;
    
    // 保存修改后的数据
    currentDoctor->setName(nameEdit->getContent());
    currentDoctor->setDepartmentId(selectedDeptId);
    currentDoctor->setPosition(selectedPosition);
    currentDoctor->setInfo(infoEdit->getContent());
    
    // 更新数据文件 (使用文档20中定义的updateDoctor函数)
    CData::updateDoctor();
}

MENU_INDEX CAdminModifyDoctorWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 3: // 搜索按钮
        {
            std::string idStr = idEdit->getContent();
            
            // 验证ID格式
            if(!validateDoctorID(idStr)) {
                MessageBox(NULL, "医生ID必须为纯数字(如1001)", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 转换为整数
            int doctorId = atoi(idStr.c_str());
            
            // 查找医生 (使用文档20中定义的findDoctorById函数)
            currentDoctor = CData::findDoctorById(doctorId);
            if(currentDoctor == NULL) {
                MessageBox(NULL, "未找到该医生ID", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 加载医生数据
            loadDoctorData();
            return STATUS_DOAGAGIN;
        }
        
        case 7: // 科室选择按钮
            if(currentDoctor == NULL) return STATUS_DOAGAGIN;
            
            deptCombo->showWindow();
            deptCombo->winRun();
            
            // 获取选择的科室
            if(!deptCombo->getSelectedText().empty()) {
                std::string selectedDept = deptCombo->getSelectedText();
                // 提取科室ID
                selectedDeptId = atoi(selectedDept.c_str());
                deptButton->setContent(selectedDept);
                deptButton->show();
            }
            return STATUS_DOAGAGIN;
            
        case 9: // 职位选择按钮
            if(currentDoctor == NULL) return STATUS_DOAGAGIN;
            
            positionCombo->showWindow();
            positionCombo->winRun();
            
            // 获取选择的职位
            selectedPosition = positionCombo->getSelectedText();
            // 去除前后空格
            int start = selectedPosition.find_first_not_of(" ");
            int end = selectedPosition.find_last_not_of(" ");
            if(start != (int)std::string::npos && end != (int)std::string::npos) {
                selectedPosition = selectedPosition.substr(start, end-start+1);
            }
            
            if(!selectedPosition.empty()) {
                positionButton->setContent("  " + selectedPosition);
                positionButton->show();
            }
            return STATUS_DOAGAGIN;
            
        case 12: // 确认按钮
            if(currentDoctor == NULL) return STATUS_DOAGAGIN;
            
            // 验证输入
            if(nameEdit->getContent().empty()) {
                MessageBox(NULL, "医生姓名不能为空", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            if(selectedDeptId == -1) {
                MessageBox(NULL, "请选择科室", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            if(selectedPosition.empty()) {
                MessageBox(NULL, "请选择职位", "错误", MB_OK | MB_ICONERROR);
                return STATUS_DOAGAGIN;
            }
            
            // 保存修改
            saveDoctorData();
            MessageBox(NULL, "医生信息修改成功", "提示", MB_OK | MB_ICONINFORMATION);
            return MENU_ADMIN;
            
        case 13: // 取消按钮
            return MENU_ADMIN;
    }
    return MENU_ADMIN;
}
