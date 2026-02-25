#include "CPatientGetTicketWin.h"

using namespace std;

CPatientGetTicketWin::CPatientGetTicketWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    string welcomeText = "欢迎，";
    welcomeText += CData::Selected_User->getName();
    welcomeText += "，用户";
    string dateStr = getTodayDate();
    
    // 创建控件
    title = new CLabel(20, 2, "预约界面");
    welcomeLabel = new CLabel(1, 4, welcomeText);
    dateLabel = new CLabel(30, 4, dateStr);
    
    // 科室选择
    deptLabel = new CLabel(5, 8, "选择科室:");
    deptButton = new CButton(15, 7, 15, 3, "     请选择科室     ");
    
    // 医生选择
    doctorLabel = new CLabel(5, 12, "选择医生:");
    doctorButton = new CButton(15, 11, 15, 3, "     请选择医生     ");
    
    // 日期选择
    dateLabel2 = new CLabel(5, 16, "选择日期:");
    dateButton = new CButton(15, 15, 15, 3, "     请选择日期     ");
    
    // 时间选择
    timeLabel = new CLabel(5, 20, "选择时间:");
    timeButton = new CButton(15, 19, 15, 3, "     请选择时间     ");
    
    // 描述输入
    descLabel = new CLabel(5, 24, "描述:");
    descEdit = new CEdit(15, 24, 20, 3, 100, 0, 3, "");
    
    // 操作按钮
    confirmButton = new CButton(10, 27, 8, 3, "   确认");
    cancelButton = new CButton(25, 27, 8, 3, "   取消");
    
    // 添加控件到窗口
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    addControl(deptLabel);
    addControl(deptButton);    // 4
    addControl(doctorLabel);
    addControl(doctorButton);  // 6
    addControl(dateLabel2);
    addControl(dateButton);    // 8
    addControl(timeLabel);
    addControl(timeButton);    // 10
    addControl(descLabel);
    addControl(descEdit);      // 12
    addControl(confirmButton);
    addControl(cancelButton);  // 14
    
    // 初始化下拉框
    loadDepartments();
    
    selectedDeptId = -1;
    selectedDoctorId = -1;
}

CPatientGetTicketWin::~CPatientGetTicketWin()
{
    delete title;
    delete welcomeLabel;
    delete dateLabel;
    delete deptLabel;
    delete deptButton;
    delete doctorLabel;
    delete doctorButton;
    delete dateLabel2;
    delete dateButton;
    delete timeLabel;
    delete timeButton;
    delete descLabel;
    delete descEdit;
    delete confirmButton;
    delete cancelButton;
    delete deptCombo;
    delete doctorCombo;
    delete dateCombo;
    delete timeCombo;
}

void CPatientGetTicketWin::loadDepartments()
{
    // 初始化科室选项
    deptOptions.clear();
    deptOptions.push_back("     1 - 内科     ");
    deptOptions.push_back("     2 - 外科     ");
    deptOptions.push_back("     3 - 儿科     ");
    deptOptions.push_back("     4 - 妇产科     ");
    deptOptions.push_back("     5 - 眼科     ");
    
    if(deptCombo!=NULL) delete deptCombo;
	deptCombo = new CComboBox(15, 7, 15, 3, deptOptions);
}

void CPatientGetTicketWin::loadDoctorsByDept(int deptId)
{
    // 根据科室ID加载医生选项
    doctorOptions.clear();
    list<CDoctor*>::iterator it;
    for(it = CData::doctorList.begin(); it != CData::doctorList.end(); ++it) {
        if((*it)->getDepartmentId() == deptId) {
        	char IDstr[20];
		    sprintf(IDstr,"%d",(*it)->getId());
            string doctorInfo = (string)IDstr + " - " + (*it)->getName();
            doctorOptions.push_back(doctorInfo);
        }
    }
    if(doctorCombo!=NULL) delete doctorCombo;
    doctorCombo = new CComboBox(15, 11, 15, 3, doctorOptions);
}

void CPatientGetTicketWin::loadAvailableDates(int doctorId)
{
    // 加载可预约日期(未来7天)
    dateOptions.clear();
    time_t now = time(0);
    tm* ltm = localtime(&now);
    
    for(int i = 1; i <= 7; i++) {
        ltm->tm_mday += 1; // 增加一天
        mktime(ltm); // 标准化时间
        
        char buf[11];
        snprintf(buf, sizeof(buf), "%04d.%02d.%02d", 
                1900 + ltm->tm_year, 1 + ltm->tm_mon, ltm->tm_mday);
        dateOptions.push_back(buf);
    }
    if(dateCombo!=NULL) delete dateCombo;
    dateCombo = new CComboBox(15, 15, 15, 3, dateOptions);
}

void CPatientGetTicketWin::loadAvailableTimes(int doctorId, const string& date)
{
    // 加载可预约时间段(上午和下午)
    timeOptions.clear();
    timeOptions.push_back("09:00-12:00");
    timeOptions.push_back("14:00-18:00");
    if(timeCombo!=NULL) delete timeCombo;
    timeCombo = new CComboBox(15, 19, 15, 3, timeOptions);
}


MENU_INDEX CPatientGetTicketWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 4: // 科室选择按钮
        {
            deptCombo->showWindow();
            deptCombo->winRun();
            
            // 获取选择的科室
            string selectedDept = deptCombo->getSelectedText();
            if(!selectedDept.empty())
            {
                // 提取科室ID
                selectedDeptId = atoi(selectedDept.c_str());
                deptButton->setContent(selectedDept);
                deptButton->show();
                
                // 加载该科室的医生
                loadDoctorsByDept(selectedDeptId);
                
                // 重置后续选择
                selectedDoctorId = -1;
                doctorButton->setContent("     请选择医生     ");
                doctorButton->show();
                
                selectedDate = "";
                dateButton->setContent("     请选择日期     ");
                dateButton->show();
                
                selectedTime = "";
                timeButton->setContent("     请选择时间     ");
                timeButton->show();
            }
            return STATUS_DOAGAGIN;
        }
            
        case 6: // 医生选择按钮
        {
            if(selectedDeptId == -1)
            {
                MessageBox(NULL, "请先选择科室", "提示", MB_OK | MB_ICONINFORMATION);
                return STATUS_DOAGAGIN;
            }
            
            doctorCombo->showWindow();
            doctorCombo->winRun();
            
            // 获取选择的医生
            string selectedDoctor = doctorCombo->getSelectedText();
            if(!selectedDoctor.empty())
            {
                string firstFourChars = selectedDoctor.substr(0, 4); // 取前 4 个字符
				selectedDoctorId = atoi(firstFourChars.c_str());
                    
                doctorButton->setContent(selectedDoctor);
                doctorButton->show();
                
                // 加载该医生的可预约日期
                loadAvailableDates(selectedDoctorId);
                
                // 重置后续选择
                selectedDate = "";
                dateButton->setContent("     请选择日期     ");
                dateButton->show();
                
                selectedTime = "";
                timeButton->setContent("     请选择时间     ");
                timeButton->show();
            }
            return STATUS_DOAGAGIN;
        }
            
        case 8: // 日期选择按钮
        {
            if(selectedDoctorId == -1)
            {
                MessageBox(NULL, "请先选择医生", "提示", MB_OK | MB_ICONINFORMATION);
                return STATUS_DOAGAGIN;
            }
            
            dateCombo->showWindow();
            dateCombo->winRun();
            
            // 获取选择的日期
            string selectedDateStr = dateCombo->getSelectedText();
            if(!selectedDateStr.empty())
            {
                // 提取日期
                size_t first = selectedDateStr.find_first_not_of(' ');
                size_t last = selectedDateStr.find_last_not_of(' ');
                selectedDate = selectedDateStr.substr(first, (last - first + 1));
                
                dateButton->setContent(selectedDateStr);
                dateButton->show();
                
                // 加载该日期的可预约时间段
                loadAvailableTimes(selectedDoctorId, selectedDate);
                
                // 重置时间选择
                selectedTime = "";
                timeButton->setContent("     请选择时间     ");
                timeButton->show();
            }
            return STATUS_DOAGAGIN;
        }
            
        case 10: // 时间选择按钮
        {
            if(selectedDate.empty())
            {
                MessageBox(NULL, "请先选择日期", "提示", MB_OK | MB_ICONINFORMATION);
                return STATUS_DOAGAGIN;
            }
            
            timeCombo->showWindow();
            timeCombo->winRun();
            
            // 获取选择的时间
            string selectedTimeStr = timeCombo->getSelectedText();
            if(!selectedTimeStr.empty())
            {
                // 提取时间
                size_t first = selectedTimeStr.find_first_not_of(' ');
                size_t last = selectedTimeStr.find_last_not_of(' ');
                selectedTime = selectedTimeStr.substr(first, (last - first + 1));
                
                timeButton->setContent(selectedTimeStr);
                timeButton->show();
            }
            return STATUS_DOAGAGIN;
        }
            
        case 13: // 确认按钮
        {
        	string description = descEdit->getContent();
        	string createTime = getTodayDate();
        	
            if(selectedTime.empty())
            {
                MessageBox(NULL, "请完成所有选择", "提示", MB_OK | MB_ICONINFORMATION);
                return STATUS_DOAGAGIN;
            }
            else if(description.size()==0)
			{
            	MessageBox(NULL, "请添加病情描述，重新预约！", "提示", MB_OK | MB_ICONINFORMATION);
                return STATUS_DOAGAGIN;
			}
            
            
            // 创建预约对象
            CAppointment* newAppointment = new CAppointment(
                CData::appointmentList.size(),	//好像只要size就好了，不要+1 
                CData::Selected_User->getPhoneNumber(),
                selectedDate,
                selectedTime,
                selectedDeptId,
                selectedDoctorId,
                description,
                "暂无",	//不写这个就不能用<<来操作文件了 
                APPOINTMENT_PENDING
            );
            
            // 添加到系统
            CData::addAppointment(newAppointment);
            
            MessageBox(NULL, "预约成功", "提示", MB_OK | MB_ICONINFORMATION);
            return MENU_PATIENT;
        }
            
        case 14: // 取消按钮
            return MENU_PATIENT;
    }
    return STATUS_DOAGAGIN;
}
