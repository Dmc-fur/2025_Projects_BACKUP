#pragma once
#include "BaseTask.h"
#include "VCodeManager.h"

// 注册任务的数据
struct RegTaskData
{
    int   clientfd; // 客户端 socket
    head  h;        // 请求头
    regist body;    // 注册请求体
};

class RegTask : public BaseTask
{
public:
    RegTask(void* data);
    ~RegTask();

    void work();
};
