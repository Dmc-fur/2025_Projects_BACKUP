#ifndef _CEDIT_H_
#define _CEDIT_H_

#include "CtrlBase.h"
/*	成员变量：x,y,width,height,content,maxlen,mode,inputType
	[坐标位置，宽高，显示内容, 允许输入的最大长度,允许输入的字符类型]
	成员函数：void show(); 显示函数
	void editKeyListen(char ch);	*/
class CEdit: public CtrlBase
{
	private:
	    int maxLen,isSecret;//[坐标位置xy，宽高wh, 是否隐式,最大长度,允许输入的字符类型]
	    int inputType;	//1-数字，2-字符，3-数字或字符 
	    
	public:
	    CEdit(	int oriX=0,int oriY=0,int oriW=0,int oriH=0,int oriMaxlen=0,
				int oriIssecret=0,int oriInputtype=0,const std::string& text = "");   
	    ~CEdit();
		void editKeyListen(char ch);
		void show();
};

#endif
