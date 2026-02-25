#include "CPatientVerifyWin.h"
#include <vector>
#include <string>
using namespace std;

CPatientVerifyWin::CPatientVerifyWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    string welcomeText = "欢迎，";
    welcomeText += CData::Selected_User->getName();
    welcomeText += "，用户";
    dateStr = getTodayDate();
    
    // 创建控件
    title = new CLabel(50, 1, "就诊取号界面");
    welcomeLabel = new CLabel(5, 3, welcomeText);
    dateLabel = new CLabel(95, 3, dateStr);
    
    searchFromEdit = new CEdit(3, 6, 7, 3, 8, 0, 0, "202507");
    searchLabel = new CLabel(19, 6, "-->");
    searchToEdit = new CEdit(25, 6, 7, 3, 8, 0, 0, "");
    searchButton = new CButton(40, 5,7, 3, "   查询日期"); 
    
    selectButton_01 =  new CButton(5,10,0,0, "");
    selectButton_02 =  new CButton(5,13,0,0, "");
    selectButton_03 =  new CButton(5,16,0,0, "");
    
    backButton = new CButton(25, 21, 6, 3, "   返回");
    tipsLabel_1 =  new CLabel(40, 22, "提示：↑↓选中预约后回车，即可进行相应操作。");
    tipsLabel_2 =  new CLabel(40, 23, "      未取号的将取号，已取号的非当日门诊可以取消预约");
    
    
    
    
    // 添加控件到窗口
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    
    addControl(searchFromEdit);
    addControl(searchLabel);
    addControl(searchToEdit);	//5
    addControl(searchButton);	//6
    addControl(selectButton_01);
    addControl(selectButton_02);
    addControl(selectButton_03);
    addControl(backButton);	// 10
    
    addControl(tipsLabel_1);
    addControl(tipsLabel_2);
    
    
    // 加载用户数据到表格，搜索日期没做好，直接初始化 
    // 准备表头
    vector<string> header;
    header.push_back("预约编号");
    header.push_back("预约时间");
    header.push_back("预约就诊时间");
    header.push_back("预约科室");
    header.push_back("预约医生");
    header.push_back("就诊状态");

    data.clear();	//不然有数据残留 
    list< CAppointment* >::iterator it;	//CData::appointmentList
    for(it = CData::appointmentList.begin(); it != CData::appointmentList.end(); ++it)
    {
    	if ( (*it)->getPatientPhone() != CData::Selected_User->getPhoneNumber() ) 	continue;
//    	else if ( CheckDateRange(
//					searchFromEdit->getContent(),searchToEdit->getContent(),
//					(*it)->getAppointmentDate() ) == 0 ) 							continue;
    	else if((*it)->getStatus() == APPOINTMENT_COMPLETED) continue;
    	else
        {
        	char buffer[20];
	        vector<string> row;
	        
	        sprintf(buffer, "%d", (*it)->getId());
	        row.push_back( (string)buffer );
	        
	        row.push_back((*it)->getAppointmentDate());
	        row.push_back((*it)->getTimeSlot());
	        row.push_back((*it)->getDepartmentName());
	        
	        CDoctor* This_Doctor = CData::findDoctorById((*it)->getDoctorId());
	        row.push_back(This_Doctor->getName());
	        row.push_back((*it)->getStatusString());
	        
	        data.push_back(row);
		}
    }
    
    if(TableControl!=NULL) delete TableControl;
    TableControl = new CTable(2,8, 8, 2, header, data, 4,6);	//8:每一格的宽度 
}

CPatientVerifyWin::~CPatientVerifyWin(){
	
}

void CPatientVerifyWin::Test_For_data(){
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

// 写入YYYYMMDD,YYYYMMDD,YYYY.MM.DD，得出最后一个是否在时间范围中 
int CPatientVerifyWin::CheckDateRange(const string& startDate, const string& endDate, const string& checkDate) 
{
    struct tm tmStart = {0}, tmEnd = {0}, tmCheck = {0};
    
    if (sscanf(startDate.c_str(), "%4d%2d%2d", 
              &tmStart.tm_year, &tmStart.tm_mon, &tmStart.tm_mday) != 3) {
        MessageBox(NULL, "起始日期格式错误！", "错误", MB_OK | MB_ICONERROR);
        return 0;
    }
    tmStart.tm_year -= 1900;
    tmStart.tm_mon -= 1;


    if (sscanf(endDate.c_str(), "%4d%2d%2d", 
              &tmEnd.tm_year, &tmEnd.tm_mon, &tmEnd.tm_mday) != 3) {
        MessageBox(NULL, "结束日期格式错误！", "错误", MB_OK | MB_ICONERROR);
        return 0;
    }
    tmEnd.tm_year -= 1900;
    tmEnd.tm_mon -= 1;


    if (sscanf(checkDate.c_str(), "%4d.%2d.%2d", 
              &tmCheck.tm_year, &tmCheck.tm_mon, &tmCheck.tm_mday) != 3) {
        MessageBox(NULL, "检查日期格式错误！", "错误", MB_OK | MB_ICONERROR);
        return 0;
    }
    tmCheck.tm_year -= 1900;
    tmCheck.tm_mon -= 1;

    // 转换为time_t
    time_t timeStart = mktime(&tmStart);
    time_t timeEnd = mktime(&tmEnd);
    time_t timeCheck = mktime(&tmCheck);

    // 检查日期有效性
    if (timeStart == -1 || timeEnd == -1 || timeCheck == -1) {
        MessageBox(NULL, "无效日期！", "错误", MB_OK | MB_ICONERROR);
        return 0;
    }

    // 起始日期是否在结束日期之前
    if (timeStart > timeEnd) {
        MessageBox(NULL, "起始日期必须在结束日期之前！", "错误", MB_OK | MB_ICONERROR);
        return 0;
    }

    bool isAfterStart = (timeCheck >= timeStart);
    bool isBeforeEnd = (timeCheck <= timeEnd);
    
    if (isAfterStart && isBeforeEnd) return 1;  // 在日期范围内
	else return 0; 
}


void CPatientVerifyWin::loadUserData()
{
    // 准备表头
    vector<string> header;
    header.push_back("预约编号");
    header.push_back("预约时间");
    header.push_back("预约就诊时间");
    header.push_back("预约科室");
    header.push_back("预约医生");
    header.push_back("就诊状态");

    data.clear();	//不然有数据残留 
    list< CAppointment* >::iterator it;	//CData::appointmentList
    for(it = CData::appointmentList.begin(); it != CData::appointmentList.end(); ++it)
    {
    	if ( (*it)->getPatientPhone() != CData::Selected_User->getPhoneNumber() ) 	continue;
    	else if((*it)->getStatus() == APPOINTMENT_COMPLETED) continue;
    	else if ( CheckDateRange(
					searchFromEdit->getContent(),searchToEdit->getContent(),
					(*it)->getAppointmentDate() ) == 0 ) 							continue;
    	else
        {
        	char buffer[20];
	        vector<string> row;
	        
	        sprintf(buffer, "%d", (*it)->getId());
	        row.push_back( (string)buffer );
	        
	        row.push_back((*it)->getAppointmentDate());
	        row.push_back((*it)->getTimeSlot());
	        row.push_back((*it)->getDepartmentName());
	        
	        CDoctor* This_Doctor = CData::findDoctorById((*it)->getDoctorId());
	        row.push_back(This_Doctor->getName());
	        row.push_back((*it)->getStatusString());
	        
	        data.push_back(row);
		}
    }
    
    //Test_For_data();
    
    if(TableControl!=NULL) delete TableControl;
    TableControl = new CTable(2, 8, 8, 2, header, data, 4,6);	//8:每一格的宽度 
}

int CPatientVerifyWin::doModify(int index)
{
    int offset = TableControl->getCurrentPage() * (TableControl->getRow() - 1);
    if (data.size() == 0) {
        MessageBox(NULL, "该日期范围内不存在预约信息", "错误", MB_OK | MB_ICONERROR);
        return 0;
    }
    else if (data.size() > index) 
    {
        list< vector<string> >::iterator it = data.begin();
        advance(it, offset + index);
        CAppointment* tempAppointment = CData::findAppointmentByID(atoi((*it)[0].c_str()));
		
		if(tempAppointment == NULL) {
			MessageBox(NULL, "未找到该预约信息", "错误", MB_OK | MB_ICONERROR);
        	return 0;
		}
        else if (tempAppointment->getStatus() == APPOINTMENT_PENDING) 
		{
            // 待取号状态，改为待就诊
            tempAppointment->setStatus(APPOINTMENT_WAITING);
            CData::updateAppointment();
            MessageBox(NULL, "取号成功，请按时就诊。若要取消，可再次点击", "提示", MB_OK | MB_ICONINFORMATION);
            loadUserData(); // 刷新数据
            return 1;
        }
        else if (tempAppointment->getStatus() == APPOINTMENT_WAITING) 
		{
            // 待就诊状态，询问是否取消
            int result = MessageBox(NULL, "是否取消该预约？", "确认", MB_YESNO | MB_ICONQUESTION);
            if (result == IDYES) {
            	if(tempAppointment->getAppointmentDate() == dateStr){
            		MessageBox(NULL, "禁止取消当日的预约！", "错误", MB_OK | MB_ICONERROR);
				}
                else{
                	tempAppointment->setStatus(APPOINTMENT_CANCELED);
	                CData::updateAppointment();
	                MessageBox(NULL, "预约已取消", "提示", MB_OK | MB_ICONINFORMATION);
	                loadUserData(); // 刷新数据
				} 
            }
            return 1;
        }
        else {
            MessageBox(NULL, "该预约状态不可变更", "提示", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
    }
    return 0;
}


MENU_INDEX CPatientVerifyWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 6:
        	loadUserData();
        	return STATUS_DOAGAGIN;
        
        case 7:
		    doModify(0);
		    return STATUS_DOAGAGIN;
		
		case 8: 
		    doModify(1);
		    return STATUS_DOAGAGIN;
		
		case 9: 
		    doModify(2);
		    return STATUS_DOAGAGIN;
        	
        case 10: // 返回按钮
            return MENU_PATIENT;
    }
    return MENU_PATIENT;
}
