#ifndef _CDOCTOR_H_
#define _CDOCTOR_H_

#include "CTools.h"
using namespace std;

class CDoctor{
	private:
		int id;
		string name;
		string pwd;
		// 所在医院只有一个，不填写
		int departmentId;	//所属科室
		string position;	//岗位
		string info;	//个人介绍
		
	public:
		CDoctor(int id, const string& name, const string& pwd, int departmentId,
	 			const string& position = "待分配", const string& info = "待填写");
		~CDoctor();
		
		// -------------  GET && SET  -------------  
		int getId();
		string getName();
		string getPwd();
		int getDepartmentId();
		string getPosition();
		string getInfo();

		void setId(int newId);
		void setName(string newName);
		void setPwd(string newPwd);
		void setDepartmentId(int newDepartmentId);
		void setPosition(string newPosition);
		void setInfo(string newInfo);
	
};

#endif
