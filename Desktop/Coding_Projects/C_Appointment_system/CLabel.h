#ifndef _CLABEL_H_
#define _CLABEL_H_

#include "CtrlBase.h"
using namespace std;

class CLabel : public CtrlBase{
	public:
		CLabel(int posX=0, int posY=0, const std::string& text="") ;
		~CLabel();
		void show();
};

#endif
