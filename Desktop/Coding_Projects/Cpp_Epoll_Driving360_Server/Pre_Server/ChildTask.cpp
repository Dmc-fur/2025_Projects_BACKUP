#include "ChildTask.h"
#include "PreServerIpc.h"
#include <iostream>
#include <unistd.h>
#include <string.h>
using namespace std;

ChildTask::ChildTask(void* data) : BaseTask(data)
{
}

ChildTask::~ChildTask()
{
}

void ChildTask::work()
{
    // 把 BaseTask 里那块 1000 字节还原成 LoginTaskData
    LoginTaskData* t = (LoginTaskData*)this->data;

    cout << "[线程任务][登录] 收到账号 = " << t->body.account
        << " 密码 = " << t->body.pwd
        << " clientfd = " << t->clientfd << endl;

    // 组装要发给后置服务器的 ShmPacket
    ShmPacket req;
    memset(&req, 0, sizeof(req));
    req.usedFlag = 1;
    req.clientfd = t->clientfd;
    req.h = t->h;                         // type = 1, length = sizeof(login)
    memcpy(req.body, &(t->body), sizeof(login)); // 登录请求体丢进去

    ShmPacket resp;
    memset(&resp, 0, sizeof(resp));

    bool ok = PreServerIpc::sendAndWait(req, resp);
    if (!ok)
    {
        cout << "[线程任务][登录] 调用后置服务器失败" << endl;
        return;
    }

    // 把后置准备好的 head 原样写回客户端
    ssize_t n1 = write(t->clientfd, &(resp.h), sizeof(resp.h));
    if (n1 <= 0)
    {
        cout << "[线程任务][登录] 写入 head 失败，clientfd = " << t->clientfd << endl;
        return;
    }

    // 登录的 body 按 RESUSER 来解析
    RESUSER resBody;
    memset(&resBody, 0, sizeof(resBody));
    memcpy(&resBody, resp.body, sizeof(RESUSER));

    ssize_t n2 = write(t->clientfd, &resBody, sizeof(resBody));
    if (n2 <= 0)
    {
        cout << "[线程任务][登录] 写入 RESUSER 失败，clientfd = " << t->clientfd << endl;
        return;
    }

    cout << "[线程任务][登录] 已将登录结果返回给客户端，msg = " << resBody.msg << endl;
}
