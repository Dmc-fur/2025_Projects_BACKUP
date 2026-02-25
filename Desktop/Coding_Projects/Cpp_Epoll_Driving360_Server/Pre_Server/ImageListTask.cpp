#include "ImageListTask.h"
#include <string.h>
#include <unistd.h>
#include <iostream>
using namespace std;

extern PreServerIpc g_preServerIpc;

ImageListTask::ImageListTask(void* data)
    : BaseTask(data)
{
}

// 真正跑在工作线程里的逻辑
void ImageListTask::work()
{
    // 1. 从 BaseTask 的 data 里把参数取出来
    ImageListTaskData* tdata = (ImageListTaskData*)this->data;
    int clientfd = tdata->clientfd;
    IMAGELIST req = tdata->body;

    cout << "[线程任务][图片列表] 收到请求 account = " << req.account
        << " page = " << req.page
        << " clientfd = " << clientfd << endl;

    // 2. 组装发给后置服务器的共享内存包
    ShmPacket shmReq;
    memset(&shmReq, 0, sizeof(shmReq));
    shmReq.clientfd = clientfd;
    shmReq.h.type = 10;                  // 10-图片列表查询
    shmReq.h.length = sizeof(IMAGELIST);
    memcpy(shmReq.body, &req, sizeof(IMAGELIST));

    ShmPacket shmResp;
    memset(&shmResp, 0, sizeof(shmResp));

    // 3. 通过已经写好的 PreServerIpc 跑一趟 前 -> 后 -> 前
    bool ok = g_preServerIpc.sendAndWait(shmReq, shmResp);
    if (!ok)
    {
        cout << "[线程任务][图片列表] 发送到后置或接收返回失败" << endl;
        // 不主动关 clientfd，让前端自己控制连接
        return;
    }

    // 4. 校验后置返回的 head
    if (shmResp.h.type != 10 || shmResp.h.length != (int)sizeof(FEEDIMAGELIST))
    {
        cout << "[线程任务][图片列表] 后置返回的 head 不符合预期, type = "
            << shmResp.h.type
            << " length = " << shmResp.h.length << endl;
        return;
    }

    // 5. 把 FEEDIMAGELIST 拷出来
    FEEDIMAGELIST listBody;
    memset(&listBody, 0, sizeof(listBody));
    memcpy(&listBody, shmResp.body, sizeof(FEEDIMAGELIST));

    cout << "[线程任务][图片列表] 查询结果 page = " << listBody.page
        << " / " << listBody.totalPage
        << " count = " << listBody.count << endl;

    // 6. 按协议给客户端回包：先 head 再 body
    head resHead;
    memset(&resHead, 0, sizeof(resHead));
    resHead.type = 10;
    resHead.length = sizeof(FEEDIMAGELIST);

    int n1 = write(clientfd, &resHead, sizeof(resHead));
    if (n1 <= 0)
    {
        cout << "[线程任务][图片列表] 发送 head 失败" << endl;
        return;
    }

    int n2 = write(clientfd, &listBody, sizeof(listBody));
    if (n2 <= 0)
    {
        cout << "[线程任务][图片列表] 发送 body 失败" << endl;
        return;
    }

    cout << "[线程任务][图片列表] 已将查询结果返回给客户端" << endl;
}
