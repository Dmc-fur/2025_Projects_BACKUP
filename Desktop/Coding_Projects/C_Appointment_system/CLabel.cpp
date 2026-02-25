#include "CLabel.h"
#include <string>
using namespace std;

CLabel::CLabel(int posX, int posY, const std::string& text) 
:CtrlBase(posX,posY,0,0,text,LABEL){

}

CLabel::~CLabel(){
	
}

void CLabel::show(){
	gotoxy(x,y);
	cout<<content;
}

