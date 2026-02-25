#include "VCodeTask.h"
#include "VCodeManager.h"
#include "SmsSender.h"
#include <iostream>
#include <string>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

using namespace std;

// 生成指定位数的数字验证码
static string generateCode(int len)
{
    string code;
    code.resize(len);
    for (int i = 0; i < len; i++)
    {
        code[i] = '0' + rand() % 10;
    }
    return code;
}

VCodeTask::VCodeTask(void* data) : BaseTask(data)
{
}

VCodeTask::~VCodeTask()
{
}

void VCodeTask::work()
{
    VCodeTaskData* t = (VCodeTaskData*)this->data;

    cout << "[线程任务][验证码] 收到验证码请求，clientfd = " << t->clientfd
        << " account = " << t->body.account << endl;

    // 初始化随机数种子（进程内只需要一次）
    static bool inited = false;
    if (!inited)
    {
        srand((unsigned int)time(NULL));
        inited = true;
    }

    // 生成 4 位数字验证码
    string code = generateCode(4);

    // 保存到验证码管理器里，绑定 account -> code
    VCodeManager::instance().setCode(t->body.account, code);

    // 调用互亿无线接口发短信，account 是手机号
    SmsSender::sendVCode(t->body.account, code);

    // 给客户端一个简单反馈，测试阶段把验证码也带回去方便调试
    RESUSER resBody;
    memset(&resBody, 0, sizeof(resBody));
    resBody.type = 3; // 约定 3 表示成功
    snprintf(resBody.msg, sizeof(resBody.msg), "%s", code.c_str());

    head resHead;
    memset(&resHead, 0, sizeof(resHead));
    resHead.type = 9;                // 验证码响应
    resHead.length = sizeof(RESUSER);

    ssize_t n1 = write(t->clientfd, &resHead, sizeof(resHead));
    if (n1 <= 0)
    {
        cout << "[线程任务][验证码] 写 head 失败，clientfd = "
            << t->clientfd << endl;
        return;
    }

    ssize_t n2 = write(t->clientfd, &resBody, sizeof(resBody));
    if (n2 <= 0)
    {
        cout << "[线程任务][验证码] 写 RESUSER 失败，clientfd = "
            << t->clientfd << endl;
        return;
    }

    cout << "[线程任务][验证码] 已返回验证码给客户端，code = " << code << endl;
}
