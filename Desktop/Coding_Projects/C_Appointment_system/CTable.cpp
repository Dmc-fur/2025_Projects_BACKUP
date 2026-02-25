#include "CTable.h"
using namespace std;

CTable::CTable(	int oriX, int oriY, int oriW, int oriH, 
	    		const vector<string>& oriHeader,
	           	const list<vector<string> >& data,	int row, int col)
: CtrlBase(oriX, oriY, oriW, oriH, "", TABLE)
{
	header = oriHeader;
	tableData = data;
	if(row<2) this->row = 2;
	else this->row = row;
	
	if(col<1) col = header.size();
	else this->col = col;
	
	currentPage = 0;
    totalPages = data.size() / (row-1) + (data.size()%(row-1)!=0);	//每页第一行要显示表头，实际只有row-1个数据栏目 
}

CTable::~CTable(){
 	
}

void CTable::show(){
	paintTable();
	paintData() ;
	//下方显示页码
	gotoxy(x+w/2-5 , y+row*(h+1)+1) ;
	cout<<"   Page:"<<currentPage+1<<" / "<<totalPages<<"   ";
}

void CTable::paintData() 
{
	paintHeader(); 
	
    int pageDataCount = row - 1;
    if (pageDataCount <= 0) return;

    int startIndex = currentPage * pageDataCount;
    int dataRow = 1;	//从第二行开始打印，第一行是留给表头header的，所以dataRow置为1，从1开始 

    list<vector<string> >::iterator it = tableData.begin();
    advance(it, startIndex);

    int cell_w = w * 2;  // 保持和paintTable中计算一致

    for ( ; it != tableData.end() && dataRow <= pageDataCount; ++it, ++dataRow) 
    {
        int printY = y + 1 + dataRow * (h + 1);  // 注意行距 h + 1 （单元格高度 + 分割线）

        int colIdx = 0;
        vector<string>::iterator vit;
        for (vit = (*it).begin(); vit != (*it).end(); ++vit) {
            // 这里加colIdx+1，不然数据会贴着竖线打印，因为每个表格符号占2字节，所以每往右一列都带来1的偏移量 
            int printX = x + colIdx * cell_w + (colIdx+1);

            gotoxy(printX, printY);

            string outStr = vit->substr(0, cell_w - 2); // 留2个空格边距
            cout << outStr;

            ++colIdx;
            if (colIdx >= col) break;
        }
    }
}

void CTable::turnPage(int offset)
{
    int newPage = currentPage + offset;
    // 边界检查
    if (newPage < 0) newPage = totalPages - 1;
	else if (newPage >= totalPages) newPage = 0;
    
    if (newPage != currentPage) {
        currentPage = newPage;
        show();
    }
}

void CTable::paintTable()
{
    int cell_w = w * 2;  // 每个格宽，中文占两个英文宽度

    // 打印顶边
    gotoxy(x, y);
    cout << "┌";
    for (int c = 0; c < col - 1; ++c) {
        for (int i = 0; i < cell_w; ++i) cout << "─";
        cout << "┬";
    }
    for (int i = 0; i < cell_w; ++i) cout << "─";
    cout << "┐";

    // 打印中间格子（行内容和横线）
    for (int r = 0; r < row - 1; ++r) 
    {
        // 打印单元格竖线和空格，单元格高度为 h
        for (int row_h = 0; row_h < h; ++row_h) {
            gotoxy(x, y + 1 + r * (h + 1) + row_h);
            for (int c = 0; c <= col; ++c) {
                cout << "│";
                if (c < col) {
                    for (int i = 0; i < cell_w; ++i) cout << " ";
                }
            }
        }

        // 打印分割横线
        gotoxy(x, y + (r + 1) * (h + 1));
        cout << "├";
        for (int c = 0; c < col - 1; ++c) {
            for (int i = 0; i < cell_w; ++i) cout << "─";
            cout << "┼";
        }
        for (int i = 0; i < cell_w; ++i) cout << "─";
        cout << "┤";
    }

    // 最后一行竖线（单元格高度）
    for (int row_h = 0; row_h < h; ++row_h) {
        gotoxy(x, y + 1 + (row - 1) * (h + 1) + row_h);
        for (int c = 0; c <= col; ++c) {
            cout << "│";
            if (c < col) {
                for (int i = 0; i < cell_w; ++i) cout << " ";
            }
        }
    }

    // 打印底边
    gotoxy(x, y + row * (h + 1));
    cout << "└";
    for (int c = 0; c < col - 1; ++c) {
        for (int i = 0; i < cell_w; ++i) cout << "─";
        cout << "┴";
    }
    for (int i = 0; i < cell_w; ++i) cout << "─";
    cout << "┘";
}

void CTable::paintHeader()
{
    int cell_w = w * 2;
    int printY = y + 1;  // 表头打印在第一行单元格内部的第一行（非边框）
    for (int colIdx = 0; colIdx < col && colIdx < header.size(); ++colIdx)
    {
        int printX = x + colIdx * cell_w + (colIdx + 1);
        gotoxy(printX, printY);
        cout << header[colIdx];
    }
}


int CTable::getCurrentPage(){
	return currentPage;
}
int CTable::getRow(){
	return row;
}

