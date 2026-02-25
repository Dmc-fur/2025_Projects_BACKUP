#include "CAdminDoctorQueryWin.h"
#include <vector>
#include <string>
#include <sstream>

using namespace std;

CAdminDoctorQueryWin::CAdminDoctorQueryWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    string welcomeText = "欢迎，";
    welcomeText += CData::ADMIN_NAME;
    welcomeText += "，管理员";
    string dateStr = getTodayDate();
    
    // 创建控件
    title = new CLabel(23, 1, "医生查询界面");
    welcomeLabel = new CLabel(3, 3, welcomeText);
    dateLabel = new CLabel(50, 3, dateStr);
    searchEdit = new CEdit(15, 5, 10, 3, 11, 0, 3, "");
    searchButton = new CButton(35, 4,7, 3, "   查询姓名");
    
    selectButton_01 =  new CButton(5,10,0,0, "");
    selectButton_02 =  new CButton(5,13,0,0, "");
    selectButton_03 =  new CButton(5,16,0,0, "");
    
    backButton = new CButton(25, 21, 6, 3, "   返回");
    
    
    // 添加控件到窗口
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    
    addControl(searchEdit);	//3
    addControl(searchButton);	//4
    addControl(selectButton_01);
    addControl(selectButton_02);
    addControl(selectButton_03);
    addControl(backButton);	// 8
    
    
    // 加载用户数据到表格，这里改为只在点按【搜素】时做，避免数据修改后与初始化的数据不一致 
    //	loadUserData();
}

CAdminDoctorQueryWin::~CAdminDoctorQueryWin(){
	
}


//void debugPrintRow(const std::vector<std::string>& row) {
//    std::cout << "=== 调试输出开始 ===" << std::endl;
//    std::cout << "行数据包含 " << row.size() << " 个字段:" << std::endl;
//    
//    // 输出每个字段的索引和内容
//    for (size_t i = 0; i < row.size(); ++i) {
//        std::cout << "[" << i << "] ";
//        
//        // 特殊处理空字符串
//        if (row[i].empty()) {
//            std::cout << "(空字符串)";
//        } else {
//            std::cout << row[i];
//        }
//        
//        // 换行（最后一个字段后不加逗号）
//        if (i != row.size() - 1) {
//            std::cout << std::endl;
//        }
//    }
//    
//    std::cout << "\n=== 调试输出结束 ===  " << std::endl << std::endl;
//    system("pause");
//}

void CAdminDoctorQueryWin::Test_For_data(){
	cout << "\n=== 调试：data 内容 ===" << endl;
	cout << "共 " << data.size() << " 条数据" << endl;
	
	// 遍历 data（list<vector<string>>）
	for (list< vector<string> >::const_iterator row_it = data.begin(); row_it != data.end(); ++row_it) {
	    const vector<string>& row = *row_it;  // 当前行的引用
	    
	    // 遍历当前行的字段（vector<string>）
	    for (vector<string>::const_iterator field_it = row.begin(); field_it != row.end(); ++field_it) {
	        const string& field = *field_it;  // 当前字段的引用
	        cout << field << " | ";
	    }
	    cout << endl;
	}
	cout << "=====================\n" << endl;
	system("pause");
}

void CAdminDoctorQueryWin::loadUserData()
{
    // 准备表头
    vector<string> header;
    header.push_back("医生ID");
    header.push_back("姓名");
    header.push_back("科室");
    header.push_back("岗位");
    header.push_back("个人介绍");


    // list< vector<string> > data;
    data.clear();	//不然有数据残留 
    // 遍历医生数据
    list< CDoctor* >::iterator it;
    for(it = CData::doctorList.begin(); it != CData::doctorList.end(); ++it)
    {
    	if ( (*it)->getName().find( searchEdit->getContent() ) == string::npos) continue;
    	else
        {
        	char buffer[20];
	        vector<string> row;
	        
	        sprintf(buffer, "%d", (*it)->getId());
	        row.push_back( (string)buffer );
	        
	        row.push_back((*it)->getName());
	        
	        memset(buffer,0,sizeof(buffer)) ;	//加个初始化
	        sprintf(buffer, "%d", (*it)->getDepartmentId());
	        row.push_back( (string)buffer );
	        
	        row.push_back((*it)->getPosition());
	        row.push_back((*it)->getInfo());
	        
	        data.push_back(row);
		}
    }
    
    //Test_For_data();
    
    if(TableControl!=NULL) delete TableControl;
    TableControl = new CTable(2, 7, 8, 2, header, data, 4,5);	//8:每一格的宽度 
}



int CAdminDoctorQueryWin::doModify(int index)
{
	int offset = TableControl->getCurrentPage() * ( TableControl->getRow() -1);
	if (data.size() > index) 
	{
        list< vector<string> >::iterator it = data.begin();
        advance( it , offset+index ); // 定位到当前页第一个医生
        CDoctor* tempDoc = CData::findDoctorById( atoi( (*it)[0].c_str() ) );	//atoi( str.c_str() )
        CAdminModifyPositionWin* modifyWin = new CAdminModifyPositionWin(10, 5, 30, 20, tempDoc);
        
        MENU_INDEX tempFlag;
        do{
        	modifyWin->showWindow();
        	modifyWin->winRun();
        	tempFlag = modifyWin->doAction();
		}while(tempFlag == STATUS_DOAGAGIN);
        
        if (tempFlag == STATUS_GOON) 
		{
            string newPosition = modifyWin->getSelectedPosition();
            if (!newPosition.empty()) 
			{
                tempDoc->setPosition(newPosition);
                CData::updateDoctor();
                loadUserData(); // 刷新数据
            }
        }
        //delete modifyWin;
        
        return 1;
    }
    else return 0;
}



MENU_INDEX CAdminDoctorQueryWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 4:
        	loadUserData();
        	return MENU_AdminDoctorQuery;
        
        case 5:
		    doModify(0);
		    return MENU_AdminDoctorQuery;
		
		case 6: 
		    doModify(1);
		    return MENU_AdminDoctorQuery;
		
		case 7: 
		    doModify(2);
		    return MENU_AdminDoctorQuery;
        	
        case 8: // 返回按钮
            return MENU_ADMIN;
    }
    return MENU_ADMIN;
}
