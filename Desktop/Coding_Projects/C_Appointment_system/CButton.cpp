#include "CButton.h"
#include <string>
using namespace std;
CButton::CButton(	int oriX, int oriY, int oriW, int oriH, const std::string& text	)
:CtrlBase(oriX,oriY,oriW,oriH,text,BUTTON)
{
	
}

CButton::~CButton(){
	
}

void CButton::show(){
    if(w&&h)paintWindow(x,y,w,h);
    gotoxy(x+1, y+1);
    cout<< this->content ;
}

