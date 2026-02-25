#include "CTools.h"

using namespace std;
string getTodayDate() 
{
    time_t now = time(0);
    tm* ltm = localtime(&now);
    // "YYYY.MM.DD" 恰好 10 个字符，再加 '\0' 一共 11
    char buf[11];
    // snprintf 会自动截断到 buf 的大小，防止溢出
    snprintf(buf, sizeof(buf), "%04d.%02d.%02d", 1900 + ltm->tm_year, 1 + ltm->tm_mon, ltm->tm_mday);
    return string(buf);
}

int getKey()
{
	char key=0;
	key = getch();
	if(key == -32 || key == 224)//输入的是方向键
	{
		key = getch();
		switch(key)
		{
			case 72:
				return KEY_UP;
			case 80:
				return KEY_DOWN;
			case 75:
				return KEY_LEFT;
			case 77:
				return KEY_RIGHT;
		}
	}
	else if(key == 13) return KEY_ENTER;
	else if(key == 27) return KEY_ESC;
	else return key;
}


//判断输入是否合法 
int IsLegalInput(char c,int CanbeNumber,int CanbeLetter)
{
	int isNumber=0,isLetter=0; 
	if(c>='0' && c<='9')isNumber=1;
	if( (c>='a' && c<='z') || (c>='A' && c<='Z') )isLetter=1;
	
	return (isNumber&&CanbeNumber)||(isLetter&&CanbeLetter);
}



void gotoxy(int x,int y)//形参
{
	HANDLE hOut;
	COORD pos= {x,y};
	hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleCursorPosition(hOut, pos);
	return ;
}

void gotoij(int i,int j){
	gotoxy(j,i);
}


void paintWindow(int pos_j,int pos_i,int w,int h)	//改回了xy形式 
{
	int i;
	gotoij(pos_i,pos_j);
	printf("┌ ");
	for(i=1;i<w;i++)printf("─ ");
	printf("┐");
	
	for(i=1;i<h;i++)
	{
		gotoij(pos_i+i,pos_j);
		printf("│ ");
		gotoij(pos_i+i,pos_j+2*w-1);
		printf(" │");
	}
	
	gotoij(pos_i+h-1,pos_j);
	printf("└ ");
	for(i=1;i<w;i++)printf("─ ");
	printf("┘");
}










