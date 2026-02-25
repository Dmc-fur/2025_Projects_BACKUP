#include "CAdminDeptQueryWin.h"

using namespace std;

CAdminDeptQueryWin::CAdminDeptQueryWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    // 初始化科室数据
    depts[0].id = 1;
    depts[0].name = "内科";
    depts[0].description = "内科疾病诊断";
    
    depts[1].id = 2;
    depts[1].name = "外科";
    depts[1].description = "外科手术和创伤治疗";
    
    depts[2].id = 3;
    depts[2].name = "儿科";
    depts[2].description = "为儿童提供服务";
    
    depts[3].id = 4;
    depts[3].name = "妇产科";
    depts[3].description = "守护妇女健康";
    
    depts[4].id = 5;
    depts[4].name = "眼科";
    depts[4].description = "眼部疾病诊断";

    string welcomeText = "欢迎，";
    welcomeText += CData::ADMIN_NAME;
    welcomeText += "，管理员";
    string dateStr = getTodayDate();
    
    // 创建控件
    title = new CLabel(23, 1, "科室查询界面");
    welcomeLabel = new CLabel(3, 3, welcomeText);
    dateLabel = new CLabel(50, 3, dateStr);
    searchEdit = new CEdit(15, 5, 10, 3, 2, 0, 0, ""); // 科室ID输入框
    searchButton = new CButton(35, 4, 7, 3, "  查询ID");
    backButton = new CButton(25, 21, 6, 3, "   返回");
    
    // 添加控件到窗口
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    addControl(searchEdit);     // 3
    addControl(searchButton);   // 4
    addControl(backButton);     // 5
    
}

CAdminDeptQueryWin::~CAdminDeptQueryWin()
{
    delete title;
    delete welcomeLabel;
    delete dateLabel;
    delete searchEdit;
    delete searchButton;
    delete backButton;
    if(TableControl != NULL) delete TableControl;
}

void CAdminDeptQueryWin::loadAllDeptData()
{
    // 准备表头
    vector<string> header;
    header.push_back("科室ID");
    header.push_back("科室名称");
    header.push_back("科室说明");

    // 准备科室数据
    list< vector<string> > data;
    
    // 添加所有科室信息
    for(int i = 0; i < 5; i++) {
        vector<string> row;
        char idStr[10];
        sprintf(idStr, "%d", depts[i].id);
        row.push_back("  K"+(string)idStr);
        row.push_back("   "+depts[i].name);
        row.push_back(depts[i].description);
        data.push_back(row);
    }
    
    // 创建表格控件
    if(TableControl != NULL) delete TableControl;
    TableControl = new CTable(2, 7, 8, 2, header, data, 4, 3); 
}

void CAdminDeptQueryWin::loadDeptById(int deptId)
{
    // 准备表头
    vector<string> header;
    header.push_back("科室ID");
    header.push_back("科室名称");
    header.push_back("科室说明");

    // 准备科室数据
    list< vector<string> > data;
    
    // 查找特定科室
    for(int i = 0; i < 5; i++) {
        if(depts[i].id == deptId) {
            vector<string> row;
            char idStr[10];
            sprintf(idStr, "%d", depts[i].id);
            row.push_back("   K"+(string)idStr);
            row.push_back("   "+depts[i].name);
            row.push_back(depts[i].description);
            data.push_back(row);
            break;
        }
    }
    
    // 创建表格控件
    if(TableControl != NULL) delete TableControl;
    TableControl = new CTable(2, 7, 8, 2, header, data, 2, 3); // 2行(1表头+1数据), 3列
}

MENU_INDEX CAdminDeptQueryWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 4: // 查询按钮
        {
            string idStr = searchEdit->getContent();
            if(!idStr.empty()) {
                int deptId = atoi(idStr.c_str());
                if(deptId >= 1 && deptId <= 5) {
                    loadDeptById(deptId);
                } else {
                    MessageBox(NULL, "请输入1-5之间的科室ID", "错误", MB_OK | MB_ICONERROR);
                }
            } else {
                // 如果输入为空，显示所有科室
                loadAllDeptData();
            }
            return STATUS_DOAGAGIN;
        }
            
        case 5: // 返回按钮
            return MENU_ADMIN;
    }
    return MENU_ADMIN;
}
