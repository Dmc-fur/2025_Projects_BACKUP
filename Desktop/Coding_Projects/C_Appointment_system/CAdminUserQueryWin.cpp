#include "CAdminUserQueryWin.h"
#include <vector>
#include <string>
#include <sstream>

using namespace std;

CAdminUserQueryWin::CAdminUserQueryWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    string welcomeText = "欢迎，";
    welcomeText += CData::ADMIN_NAME;
    welcomeText += "，管理员";
    string dateStr = getTodayDate();
    
    // 创建控件
    title = new CLabel(23, 1, "用户查询界面");
    welcomeLabel = new CLabel(3, 3, welcomeText);
    dateLabel = new CLabel(50, 3, dateStr);
    backButton = new CButton(25, 21, 6, 3, "   返回");
    searchEdit = new CEdit(15, 5, 10, 3, 11, 0, 2, "");
    searchButton = new CButton(35, 4,7, 3, "  查询手机号");
    
    // 添加控件到窗口
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    addControl(backButton);
    addControl(searchEdit);
    addControl(searchButton);
    
    // 加载用户数据到表格
    loadUserData();
}

CAdminUserQueryWin::~CAdminUserQueryWin(){
	
}

void CAdminUserQueryWin::loadUserData()
{
    // 准备表头
    vector<string> header;
    header.push_back("手机号");
    header.push_back("姓名");
    header.push_back("身份证号");


    list< vector<string> > data;
    // 遍历用户数据
    map<string, CPatient*>::iterator it;
    for(it = CData::userMap.begin(); it != CData::userMap.end(); ++it)
    {
    	if ( it->first.find(searchEdit->getContent()) == string::npos) continue;
    	else
        {
        	CPatient* user = it->second;
	        vector<string> row;
	        row.push_back(user->getPhoneNumber());
	        row.push_back(user->getName());
	        row.push_back(user->getIdentity());
	        data.push_back(row);
		}
    }
    
    TableControl = new CTable(2, 7, 8, 2, header, data, 4, 3);	//8:每一格的宽度 
}

MENU_INDEX CAdminUserQueryWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 3: // 返回按钮
            return MENU_ADMIN;
        case 5:
        	loadUserData();
        	return MENU_AdminUserQuery;
    }
    return MENU_ADMIN;
}
