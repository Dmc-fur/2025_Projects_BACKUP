#pragma once
#include "BaseTask.h"

struct LoginTaskData
{
    int   clientfd; // 客户端 socket
    head  h;        // 请求头
    login body;     // 登录请求体
};

class ChildTask :
    public BaseTask
{
public:
    ChildTask(void* data);
    ~ChildTask();

    void work();



protected:

};

