#ifndef _CTOOLS_H_	//若未定义过
#define _CTOOLS_H_	//标识这个头文件

#include<iostream>
#include <stdio.h>
#include <stdlib.h>
//#include <math.h>
#include <conio.h>
#include <windows.h>
#include <string.h>
#include <string>
#include <ctime>

#define KEY_DOWN 280
#define KEY_UP 272
#define KEY_LEFT 275
#define KEY_RIGHT 277
#define KEY_ENTER 13
#define KEY_ESC 27

std::string getTodayDate() ;	//返回一个字符串，格式为YYYY.MM.DD 

void gotoxy(int x,int y);
void gotoij(int i,int j);
void paintWindow(int i,int j,int w,int h); 

int getKey();

int IsLegalInput(char c,int CanbeNumber,int CanbeLetter);

#endif
