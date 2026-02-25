#include "CComboBox.h"
#include <cstring>
using namespace std;

CComboBox::CComboBox(int x, int y, int w, int h, const vector<string>& btnContents, int itemH)
:CWindow(x,y,w,h)
{
	itemH = 3; 
    for (int i = 0; i < 20; i++) {
        ctrlArr[i] = NULL;
    }
    
    contents = btnContents;	//记录内容 
    // 创建按钮控件
    for (size_t i = 0; i < btnContents.size(); i++)
    {
        CButton* btn = new CButton(x, y+i*itemH, w, itemH, btnContents[i]);
        this->addControl(btn);
	}
}

CComboBox::~CComboBox()
{
    // 释放所有动态创建的按钮控件
    for (int i = 0; i < ctrlCount; i++) 
	{
        if (ctrlArr[i] != NULL) 
		{
            delete ctrlArr[i];
            ctrlArr[i] = NULL;
        }
    }
}

MENU_INDEX CComboBox:: doAction(){
	
}

void CComboBox::showWindow()
{
	paintWindow(x,y,w,h); 
	for(int i=0;i<ctrlCount;i++){	
		 this->ctrlArr[i]->show();
	}
}

string CComboBox::getSelectedText() 
{
    if (ctrlIndex >= 0 && ctrlIndex < contents.size())
    {
        return contents[ctrlIndex];
    }
    return "";
}
