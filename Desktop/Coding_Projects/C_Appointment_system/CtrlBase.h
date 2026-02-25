#ifndef _CTRLBASE_H_
#define _CTRLBASE_H_

#include "CTools.h"

#define LABEL 1
#define BUTTON 2
#define EDIT 3
#define TABLE 4

class CtrlBase
{
	public:
	    CtrlBase(int oriX=0, int oriY=0, int oriW=0, int oriH=0,const std::string& content = "", int ctrlType = 0);
		virtual ~CtrlBase(); 
		
		virtual void show();
		virtual void editKeyListen(char key);
		
	    void setPos(int newX, int newY);
	    void setSize(int newW, int newH);
	    
	    std::string getContent();
    	void setContent(const std::string& newContent);
	    void ReSetContent();
	    
	    void setctrlType(int ctrlType);
	    int getctrlType();
	    
	    //基本函数 
	    int getX();
	    void setX(int x);
	    int getY();
	    void setY(int y);
	    int getwidth();
		void setwidth(int width);
		int getHeight();
		void setHeight(int Height);
		
	protected:
	    int x,y,w,h;//[坐标位置xy，宽高wh]
	    int ctrlType;
		std::string content;
};

#endif
