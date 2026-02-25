#ifndef _CWINDOW_H_
#define _CWINDOW_H_

#include <typeinfo>	//根据网上的教程，试着使用typeid来判断控件类型 

#include "CLabel.h"
#include "CButton.h"
#include "CEdit.h"
#include "CTools.h"
#include "CTable.h"

typedef enum Menu{
	MENU_EXIT,	
	MENU_WELCOME,
	MENU_LOGIN,
	MENU_REGIST,
	MENU_PATIENT,
	MENU_DOCTOR,
	MENU_ADMIN,
	MENU_AdminUserQuery,
	MENU_AdminDoctorQuery,
	STATUS_GOON,	//某些判断语句中用来判定是否执行了有效操作 
	STATUS_GOBACK,
	STATUS_DOAGAGIN
}MENU_INDEX;


class CWindow
{
	public:
		CWindow(int oriX=0, int oriY=0, int oriW=30, int oriH=30, int oriCount=0, int oriIndex=0);
		
//每个详细窗口中包含的控件不一样，所以要根据窗口具体情况释放 
		virtual ~CWindow();	
//因此，利用虚析构函数，使得基类指针可以指向派生类指针执行派生类析构函数 
		
		//传入控件数组、新控件、下标，添加控件。 并把i+1 
		void addControl(CtrlBase* control); 
		
		virtual void showWindow();//清屏，然后打印各个控件，展示窗口 
		//添加用户、查询等界面，需要做额外的展示和操作，需要重写  所以改用虚函数 
		
		void winRun();//光标根据输入的上下左右在各个控件间跳转，直到遇到回车方可return 
		//virtual MENU_INDEX doAction() = 0;	//纯虚函数 - pure abstract - 每个界面执行自己对应的跳转操作 
		//这里返回值设为MENU_INDEX，后续直接通过返回值做界面跳转 
		virtual MENU_INDEX doAction();	//改为虚函数方便使用 
		
		int getX();
	    void setX(int x);
	    int getY();
	    void setY(int y);
	    int getwidth();
		void setwidth(int width);
		int getHeight();
		void setHeight(int Height);
		int getctrlIndex();
		CTable* TableControl;
		
	protected:
	    int x,y,w,h;//[坐标位置xy，宽高wh]
		CtrlBase * ctrlArr[20];	//控件指针数组
		int ctrlCount;	//当前控件个数 
		int ctrlIndex;	//当前停留在哪个控件上 
		
		void addTip(string TipText);	//用来报错的， 会跳到页面底部，显示一段文字，然后system("pause") 
};


#endif 
