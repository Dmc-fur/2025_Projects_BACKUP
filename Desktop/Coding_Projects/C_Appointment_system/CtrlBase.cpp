#include "CtrlBase.h"
#include <cstring>
#include <iostream>
#include <cstdio>
using namespace std;

CtrlBase::CtrlBase(int x,int y,int width,int height,const std::string& content,int ctrlType)
{
    this->x = x;
    this->y = y;
    this->w = width;
    this->h = height;
    this->content = content;
    this->ctrlType = ctrlType;
}

CtrlBase::~CtrlBase(){
    //string 不需要手动释放 
}

void CtrlBase::setctrlType(int ctrlType){
	this->ctrlType = ctrlType;
}
int CtrlBase::getctrlType(){
	return this->ctrlType;
}


void CtrlBase::editKeyListen(char key){
	
}

void CtrlBase::show(){
    paintWindow(x,y,w,h);
    gotoxy(x+1, y+1);
    cout<<content;
}

void CtrlBase::setPos(int newX, int newY) {
    x = newX;
    y = newY;
}

void CtrlBase::setSize(int newW, int newH) {
    w = newW;
    h = newH;
}

// 获取内容指针
string CtrlBase::getContent() {
    return content; 
}


void CtrlBase::setContent(const string& newContent) 
{
    this->content = newContent;
}

void CtrlBase::ReSetContent(){
	content.clear();
}


// 基本属性访问器
int CtrlBase::getX() { return x; }
void CtrlBase::setX(int x) { this->x = x; }

int CtrlBase::getY() { return y; }
void CtrlBase::setY(int y) { this->y = y; }

int CtrlBase::getwidth() { return w; }
void CtrlBase::setwidth(int width) { w = width; }

int CtrlBase::getHeight() { return h; }
void CtrlBase::setHeight(int Height) { h = Height; }



