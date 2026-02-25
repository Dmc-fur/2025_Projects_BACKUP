#include "VideoTask.h"
#include "PreServerIpc.h"
#include "ShmPacket.h"

#include <unistd.h>
#include <string.h>
#include <iostream>
using namespace std;

VideoUploadTask::VideoUploadTask(void* data)
    : BaseTask(data)
{
}

VideoUploadTask::~VideoUploadTask()
{
}

// 线程池中真正执行的视频上传任务
void VideoUploadTask::work()
{
    // 1. 还原任务数据
    VideoUploadTaskData* t = (VideoUploadTaskData*)this->data;

    cout << "[前置][视频上传任务] 开始处理，clientfd = " << t->clientfd << endl;
    cout << "    account = " << t->body.account
        << " name = " << t->body.name
        << " path = " << t->body.path << endl;

    // 2. 组装发给后置服务器的共享内存包
    ShmPacket req;
    memset(&req, 0, sizeof(req));
    req.usedFlag = 1;
    req.clientfd = t->clientfd;

    req.h.type = 5;                         // 5-视频上传
    req.h.length = sizeof(VIDEOUPLOAD);
    memcpy(req.body, &(t->body), sizeof(VIDEOUPLOAD));

    ShmPacket resp;
    memset(&resp, 0, sizeof(resp));

    // 3. 通过 PreServerIpc 发送给后置，并等待结果
    bool ok = PreServerIpc::sendAndWait(req, resp);
    if (!ok)
    {
        cout << "[前置][视频上传任务] 与后置服务器通信失败" << endl;

        // 构造一个失败的 FEEDVIDEO 返回给客户端
        FEEDVIDEO out;
        memset(&out, 0, sizeof(out));
        out.type = 1;   // 约定 1 表示失败
        strncpy(out.msg, "后置服务器不可用", sizeof(out.msg) - 1);

        head hResp;
        memset(&hResp, 0, sizeof(hResp));
        hResp.type = 5;
        hResp.length = sizeof(FEEDVIDEO);

        write(t->clientfd, &hResp, sizeof(hResp));
        write(t->clientfd, &out, sizeof(out));
        return;
    }

    // 4. 检查后置返回的 head 是否符合预期
    if (resp.h.type != 5 || resp.h.length != (int)sizeof(FEEDVIDEO))
    {
        cout << "[前置][视频上传任务] 后置返回的 head 不符合预期，type = "
            << resp.h.type << " length = " << resp.h.length << endl;

        FEEDVIDEO out;
        memset(&out, 0, sizeof(out));
        out.type = 1;
        strncpy(out.msg, "后置返回数据异常", sizeof(out.msg) - 1);

        head hResp;
        memset(&hResp, 0, sizeof(hResp));
        hResp.type = 5;
        hResp.length = sizeof(FEEDVIDEO);

        write(t->clientfd, &hResp, sizeof(hResp));
        write(t->clientfd, &out, sizeof(out));
        return;
    }

    // 5. 解析后置返回的 FEEDVIDEO
    FEEDVIDEO body;
    memset(&body, 0, sizeof(body));
    memcpy(&body, resp.body, sizeof(body));

    cout << "[前置][视频上传任务] 后置返回结果: type = "
        << body.type << " msg = " << body.msg << endl;

    // 6. 把结果写回给前端客户端
    head hResp;
    memset(&hResp, 0, sizeof(hResp));
    hResp.type = 5;
    hResp.length = sizeof(FEEDVIDEO);

    ssize_t n1 = write(t->clientfd, &hResp, sizeof(hResp));
    if (n1 <= 0)
    {
        cout << "[前置][视频上传任务] 写 head 失败，clientfd = " << t->clientfd << endl;
        return;
    }

    ssize_t n2 = write(t->clientfd, &body, sizeof(body));
    if (n2 <= 0)
    {
        cout << "[前置][视频上传任务] 写 FEEDVIDEO 失败，clientfd = " << t->clientfd << endl;
        return;
    }

    cout << "[前置][视频上传任务] 已将处理结果返回给客户端" << endl;
}
