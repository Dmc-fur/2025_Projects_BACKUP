#include "RegTask.h"
#include "PreServerIpc.h"
#include <iostream>
#include <string.h>
#include <unistd.h>
using namespace std;

RegTask::RegTask(void* data) : BaseTask(data)
{
}

RegTask::~RegTask()
{
}

void RegTask::work()
{
    RegTaskData* t = (RegTaskData*)this->data;

    cout << "[线程任务][注册] 收到账号 = " << t->body.account
        << " pwd = " << t->body.pwd
        << " nickname = " << t->body.nickname
        << " vCode = " << t->body.vCode
        << " clientfd = " << t->clientfd << endl;

    // 先校验验证码（在前置服务器本地校验，不去找互亿无线）
    bool vcodeOk = VCodeManager::instance().checkCode(
        t->body.account,
        t->body.vCode
    );

    if (!vcodeOk)
    {
        // 验证码错误或过期，直接给客户端返回，不走后置服务器
        RESUSER resBody;
        memset(&resBody, 0, sizeof(resBody));
        resBody.type = 2; // 约定 2 表示注册失败（验证码问题）
        strcpy(resBody.msg, "vcode error or expired");

        head resHead;
        memset(&resHead, 0, sizeof(resHead));
        resHead.type = 2;               // 注册响应
        resHead.length = sizeof(RESUSER);

        ssize_t n1 = write(t->clientfd, &resHead, sizeof(resHead));
        if (n1 <= 0)
        {
            cout << "[线程任务][注册] 写 head 失败，clientfd = "
                << t->clientfd << endl;
            return;
        }

        ssize_t n2 = write(t->clientfd, &resBody, sizeof(resBody));
        if (n2 <= 0)
        {
            cout << "[线程任务][注册] 写 RESUSER 失败，clientfd = "
                << t->clientfd << endl;
            return;
        }

        cout << "[线程任务][注册] 验证码校验失败，直接返回" << endl;
        return;
    }

    // 验证码正确，用完即清
    VCodeManager::instance().clearCode(t->body.account);

    // 验证码通过后，再把注册请求转发给后置服务器去操作数据库
    ShmPacket req;
    memset(&req, 0, sizeof(req));
    req.usedFlag = 1;
    req.clientfd = t->clientfd;
    req.h = t->h;
    memcpy(req.body, &(t->body), sizeof(regist));

    ShmPacket resp;
    memset(&resp, 0, sizeof(resp));

    bool ok = PreServerIpc::sendAndWait(req, resp);
    if (!ok)
    {
        cout << "[线程任务][注册] 调用后置服务器失败" << endl;
        return;
    }

    // 3. 把后置服务器返回的 RESUSER 回给客户端
    RESUSER resBody;
    memset(&resBody, 0, sizeof(resBody));
    memcpy(&resBody, resp.body, sizeof(RESUSER));

    // 写 head
    ssize_t n1 = write(t->clientfd, &(resp.h), sizeof(resp.h));
    if (n1 <= 0)
    {
        cout << "[线程任务][注册] 写 head 失败，clientfd = "
            << t->clientfd << endl;
        return;
    }

    // 写 body
    ssize_t n2 = write(t->clientfd, &resBody, sizeof(resBody));
    if (n2 <= 0)
    {
        cout << "[线程任务][注册] 写 RESUSER 失败，clientfd = "
            << t->clientfd << endl;
        return;
    }

    cout << "[线程任务][注册] 已将注册结果返回给客户端，msg = "
        << resBody.msg << endl;
}
