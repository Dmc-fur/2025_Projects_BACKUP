#include "CEdit.h"
#include <string>
using namespace std;
CEdit::CEdit(	int oriX, int oriY, int oriW, int oriH, int oriMaxlen,
             	int oriIssecret, int oriInputtype, const std::string& text	)
:CtrlBase(oriX,oriY,oriW,oriH,text,EDIT)
{
    maxLen = oriMaxlen;
	isSecret = oriIssecret;
    inputType = oriInputtype;	//0-数字，1-字符，2-数字或字符 
}
CEdit::~CEdit(){
	
}

void CEdit::show(){
    paintWindow(x-1,y-1,w,h);
    gotoxy(x, y);
    //需要根据显示模式，明文正常打印，密文******  所以这里要判断模式
    if(isSecret){
    	for(int i=0; i< this->content.size() ;i++) cout<<'*';
	}
	else cout<< this->content ;
}


void CEdit::editKeyListen(char key)
{
	int i=content.size();
	if(inputType == 3)	//中文输入特判 
	{
		if( key == '\b' )
		{
			if(i){
				content.erase(content.size() - 1);
				content.erase(content.size() - 1);
				printf("\b \b\b \b");
			}
		}
		else if((unsigned char)key>=0xA1 && (unsigned char)key<=0xFE)
		{
			//注意中文是2个字节
			char ch2;
			ch2 = getch();
			if((unsigned char)ch2>=0xA1 && (unsigned char)ch2<=0xFE)
			{
				this->content += key;	//string类型最好直接用+=而非用下标操作，容易出bug 
				this->content += ch2;
				if(isSecret)cout<<"**";
				else{
					cout<<key<<ch2;
				}
			}
		}
	}
	else if	( i < maxLen && 
		IsLegalInput( key,(inputType==0 || inputType==2),(inputType==1 || inputType==2) ) )//char c,int CanbeNumber,int CanbeLetter
	{
		content += key;
		if(isSecret)putch('*');
		else putch(key);
		return;
	}
	else if( i && key == '\b')
	{
		content.erase(content.size() - 1);
		printf("\b \b"); 
	}
}





