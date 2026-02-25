#pragma once
#include "BaseTask.h"
#include "protocol.h"

// 处理 type=9（获取验证码）的任务数据
struct VCodeTaskData
{
    int   clientfd; // 客户端 socket
    head  h;        // 请求头
    VCODE body;     // 验证码请求体（里边目前就一个 account）
};

class VCodeTask : public BaseTask
{
public:
    VCodeTask(void* data);
    ~VCodeTask();

    void work();
};
