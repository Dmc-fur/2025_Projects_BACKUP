#include "BaseTask.h"


BaseTask::BaseTask(void* data)
{
	bzero(this->data, sizeof(this->data));
	memcpy(this->data, data, sizeof(this->data));
}

BaseTask::~BaseTask()
{

}
