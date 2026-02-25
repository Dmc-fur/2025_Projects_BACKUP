#pragma once
#include "protocol.h"
#include <string.h>
#include <iostream>
#include <unistd.h>


class BaseTask
{
public:
	BaseTask(void * data);
	virtual ~BaseTask();

	virtual void work() = 0;

protected:
	char data[1000];
};

