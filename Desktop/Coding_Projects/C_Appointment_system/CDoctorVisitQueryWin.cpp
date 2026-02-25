#include "CDoctorVisitQueryWin.h"
#include "CDoctorAppointmentDetailWin.h"
#include <vector>
#include <string>
#include <sstream>
using namespace std;

CDoctorVisitQueryWin::CDoctorVisitQueryWin(int x, int y, int w, int h)
:CWindow(x, y, w, h)
{
    currentDate = getTodayDate();
    string welcomeText = "欢迎，";
    welcomeText += CData::Selected_Doctor->getName();
    welcomeText += "，医生";
    
    // 创建控件
    title = new CLabel(23, 1, "今日就诊查询");
    welcomeLabel = new CLabel(3, 3, welcomeText);
    dateLabel = new CLabel(50, 3, currentDate);
    tipsLabel = new CLabel(5, 5, "提示：使用↑↓选择预约，按Enter键查看详情");
    backButton = new CButton(25, 21, 6, 3, "   返回");
    
    selectButton_01 = new CButton(5, 11, 0, 0, "");
    selectButton_02 = new CButton(5, 14, 0, 0, "");
    selectButton_03 = new CButton(5, 17, 0, 0, "");
    
    // 添加控件
    addControl(title);
    addControl(welcomeLabel);
    addControl(dateLabel);
    addControl(tipsLabel);
    addControl(backButton);
    addControl(selectButton_01);
    addControl(selectButton_02);
    addControl(selectButton_03);
    
    // 加载数据
    loadAppointmentData();
}

CDoctorVisitQueryWin::~CDoctorVisitQueryWin(){}

void CDoctorVisitQueryWin::loadAppointmentData()
{
    // 准备表头
    vector<string> header;
    header.push_back("预约ID");
    header.push_back("患者手机");
    header.push_back("时间段");
    header.push_back("患者描述");

    // 清空旧数据
    data.clear();
    
    // 遍历预约数据
    list<CAppointment*>::iterator it;
    for(it = CData::appointmentList.begin(); it != CData::appointmentList.end(); ++it)
    {
        // 筛选条件：当日、待就诊、当前医生的预约
        if((*it)->getAppointmentDate() == currentDate && 
           (*it)->getStatus() == APPOINTMENT_WAITING &&
           (*it)->getDoctorId() == CData::Selected_Doctor->getId())
        {
            vector<string> row;
            char idStr[20];
            sprintf(idStr, "%d", (*it)->getId());
            row.push_back(idStr);
            row.push_back((*it)->getPatientPhone());
            row.push_back((*it)->getTimeSlot());
            
            // 截断过长的描述
            string desc = (*it)->getDescription();
            if(desc.length() > 15) {
                desc = desc.substr(0, 15) + "...";
            }
            row.push_back(desc);
            
            data.push_back(row);
        }
    }
    
    // 创建表格
    if(TableControl != NULL) delete TableControl;
    TableControl = new CTable(2, 7, 8, 2, header, data, 4, 4);
}

MENU_INDEX CDoctorVisitQueryWin::doAction()
{
    switch(this->ctrlIndex)
    {
        case 4: // 返回按钮
            return MENU_DOCTOR;
            
        case 5: // 选择预约1
        case 6: // 选择预约2
        case 7: // 选择预约3
        {
            int index = this->ctrlIndex - 5; // 计算选中的索引
            int offset = TableControl->getCurrentPage() * (TableControl->getRow() - 1);
            
            if(data.size() > (offset + index)) 
            {
                list< vector<string> >::iterator it = data.begin();
                advance(it, offset + index);
                
                int appointmentId = atoi((*it)[0].c_str());
                CAppointment* appointment = CData::findAppointmentByID(appointmentId);
                
                if(appointment != NULL) 
                {
                    // 创建详情窗口
                    CDoctorAppointmentDetailWin* detailWin = 
                        new CDoctorAppointmentDetailWin(0,0, 40, 25, appointment);
                    
                    do {
                        detailWin->showWindow();
                        detailWin->winRun();
                    } while(detailWin->doAction() == STATUS_DOAGAGIN);
                    
                    delete detailWin;
                    
                    // 刷新数据（状态可能已改变）
                    loadAppointmentData();
                }
            }
            return STATUS_DOAGAGIN;
        }
    }
    return MENU_DOCTOR;
}
