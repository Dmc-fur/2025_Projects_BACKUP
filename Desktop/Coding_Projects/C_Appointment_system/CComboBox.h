#ifndef _CCOMBOBOX_H_
#define _CCOMBOBOX_H_

#include "CWindow.h"
#include "CButton.h"
#include <vector>
#include <string>
using namespace std;

class CComboBox : public CWindow
{
	public:
	    CComboBox(int oriX, int oriY, int oriW, int oriH,const vector<string>& btnContents,int itemH = 3);
	    virtual ~CComboBox();
	    
	    // 显示下拉框，区别在于不清屏 
	    virtual void showWindow() ;
	    
	    // 获取当前选中的内容
	    string getSelectedText();
	    
	    // 设置下拉框是否展开
	    void setExpanded(bool expanded);
	    bool isExpanded() const;
	
		virtual MENU_INDEX doAction();	//空实现 
	private:
	    vector<std::string> contents;  // 下拉选项内容
	    bool IsExpanded;                      // 是否展开状态
	    int itemH;                     // 每个选项的高度
};

#endif
