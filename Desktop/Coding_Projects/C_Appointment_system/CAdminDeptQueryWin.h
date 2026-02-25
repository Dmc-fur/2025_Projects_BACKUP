#ifndef _CADMINDEPTQUERYWIN_H_
#define _CADMINDEPTQUERYWIN_H_

#include "CWindow.h"
#include "CData.h"
#include "CTable.h"

class CAdminDeptQueryWin : public CWindow
{
public:
    CAdminDeptQueryWin(int x = 0, int y = 0, int w = 30, int h = 25);
    ~CAdminDeptQueryWin();
    
    virtual MENU_INDEX doAction();
    
private:
    void loadAllDeptData();  // 加载所有科室数据
    void loadDeptById(int deptId); // 根据ID加载特定科室数据
    
    CLabel* title;
    CLabel* welcomeLabel;
    CLabel* dateLabel;
    CEdit* searchEdit;      // 科室ID输入框
    CButton* searchButton;  // 查询按钮
    CButton* backButton;
    
    // 科室信息结构
    struct DeptInfo {
        int id;
        std::string name;
        std::string description;
    };
    
    // 科室数据
    DeptInfo depts[5];
};

#endif
