#include "CWindow.h"
using namespace std;

CWindow::CWindow(int oriX, int oriY, int oriW, int oriH, int oriCount, int oriIndex)
{
    x = oriX;	y = oriY;	w = oriW;	h = oriH;
    ctrlCount = oriCount;
    ctrlIndex = oriIndex;
    int i=0;
    for (i = 0; i < 20; i++) ctrlArr[i] = NULL;
    TableControl = NULL;
}

CWindow:: ~CWindow(){
	for(int i=0;ctrlArr[i]!=NULL;i++){
		delete ctrlArr[i];
	}
	if(TableControl!=NULL) delete TableControl;
}

void CWindow::addControl(CtrlBase* control){
	if (ctrlCount < 20) ctrlArr[ctrlCount++] = control;
}


void CWindow::showWindow()
{
	system("cls");  // 清屏
	paintWindow(x,y,w,h); 	//大窗口打印。
	int i=0;
	for(i=0;i<ctrlCount;i++)
	{	
		this->ctrlArr[i]->show();
	}
	if(this->TableControl != NULL) this->TableControl->show();
}

MENU_INDEX CWindow::doAction(){
	MessageBox(NULL,"该处doAction未定义，请勿直接使用基类虚函数。", "错误提示", MB_OK | MB_ICONINFORMATION);
	return MENU_EXIT;
}

void CWindow::winRun()
{
    int i = ctrlIndex, now_input_key = 0;
    while(1)
    {
        now_input_key = getKey();
        switch(now_input_key)
        {
            case KEY_UP:
                do {
                    if(i) i--;
                    else i = this->ctrlCount - 1;
                    
                    if(ctrlArr[i]->getctrlType() == EDIT)
                    {
                        gotoxy(ctrlArr[i]->getX() + ctrlArr[i]->getContent().size() + 1, 
                               ctrlArr[i]->getY());
                        break;
                    }
                    else if(ctrlArr[i]->getctrlType() == BUTTON)
                    {
                        gotoxy(ctrlArr[i]->getX() + 2, 
                               ctrlArr[i]->getY() + 1);
                        break;
                    }
                } while(1);
                break; 
                
            case KEY_DOWN:
                do {
                    if(i >= this->ctrlCount - 1) i = 0;
                    else i++; 
                    
                    if(ctrlArr[i]->getctrlType() == EDIT)
                    {
                        gotoxy(ctrlArr[i]->getX() + ctrlArr[i]->getContent().size(), 
                               ctrlArr[i]->getY());
                        break;
                    }
                    else if(ctrlArr[i]->getctrlType() == BUTTON)
                    {
                        gotoxy(ctrlArr[i]->getX() + 2, ctrlArr[i]->getY() + 1);
                        break;
                    }
                } while(1);
                break;
                
            case KEY_ENTER:
                if(ctrlArr[i]->getctrlType() == BUTTON)
                {
                    ctrlIndex = i;
                    return;
                }
                break;
                
            default:
                if(ctrlArr[i]->getctrlType() == EDIT)
                {
                    //static_cast<CEdit*> (this->ctrlArr[i]) -> editKeyListen(now_input_key);
                    (this->ctrlArr[i]) -> editKeyListen(now_input_key);
                }
                else if(TableControl!=NULL)
                {
                	if(now_input_key == KEY_LEFT)
                	{
                		TableControl->turnPage(-1);
					}
                	else if(now_input_key == KEY_RIGHT)
                	{
                		TableControl->turnPage(1);
					}
				}
                break;    
        }
    } 
}


// 基本属性访问器
int CWindow::getX() { return x; }
void CWindow::setX(int x) { this->x = x; }

int CWindow::getY() { return y; }
void CWindow::setY(int y) { this->y = y; }

int CWindow::getwidth() { return w; }
void CWindow::setwidth(int width) { w = width; }

int CWindow::getHeight() { return h; }
void CWindow::setHeight(int Height) { h = Height; }

int CWindow::getctrlIndex(){ return ctrlIndex; }


void CWindow::addTip(string TipText)	//用来报错的， 会跳到页面底部，显示一段文字，然后system("pause") 
{
	gotoxy(0,y+h+2);
	cout<<" ===== "<<TipText<<" ===== "<<endl;
	system("pause");
}
