#ifndef _CBUTTON_H_
#define _CBUTTON_H_

#include "CtrlBase.h"

class CButton: public CtrlBase
{
	public:
	    CButton(int oriX=0,int oriY=0,int oriW=0,int oriH=0,const std::string& text = "");  
	    ~CButton();
	    void show();
};

#endif
