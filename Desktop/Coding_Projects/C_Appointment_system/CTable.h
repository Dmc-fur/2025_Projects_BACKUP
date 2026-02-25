/*	这里把实现表格打印和数据选择分为三步：
	1、表格类的paintTable打印表格本身，宽高一致
	2、用gotoxy()的形式，打印通过list < vector<string> >传入的数据
	3、打印数据后，Table类的任务到此为止。
	4、CTable会存储最大页数和当前页数，如果需要找到这个数据则进行相应运算		*/
#ifndef _CTABLE_H_
#define _CTABLE_H_

#include "CtrlBase.h"
#include "CTools.h"
#include <list>
#include <vector>
#include <string>
using namespace std;

class CTable : public CtrlBase
{
public:
    CTable(	int oriX, int oriY, int oriW, int oriH, 
    		const vector<string>& oriHeader,
           	const list<vector<string> >& data,
			int row = 5,int col = -1);
    ~CTable();
    
    void paintTable();
    void paintData();
    void turnPage(int offset);
    void paintHeader();
    
    void show();
	//void editKeyListen(char key);
	
	int getCurrentPage();
	int getRow();
    
private:
	int row,col;
    list< vector<string> > tableData;
    vector<string> header;
    int currentPage;
    int totalPages;
    
};

#endif
