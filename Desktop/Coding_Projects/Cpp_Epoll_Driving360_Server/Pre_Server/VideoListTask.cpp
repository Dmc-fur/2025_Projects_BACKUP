#include "VideoListTask.h"

VideoListTask::VideoListTask(void* data)
    : BaseTask(data)
{
}

void VideoListTask::work()
{
    VideoListTaskData* d = (VideoListTaskData*)this->data;
    if (d == NULL)
    {
        cout << "[线程任务][视频列表] 任务数据为空" << endl;
        return;
    }

    cout << "[线程任务][视频列表] 收到账号 = " << d->body.account
        << " page = " << d->body.page
        << " clientfd = " << d->clientfd << endl;

    // 1. 连接共享内存
    PreToPostMemory preToPost;
    PostToPreMemory postToPre;

    if (!preToPost.init() || !postToPre.init())
    {
        cout << "[线程任务][视频列表] 共享内存初始化失败" << endl;
        return;
    }

    ShmPacket* reqPkt = preToPost.getPacket();
    ShmPacket* resPkt = postToPre.getPacket();

    if (reqPkt == NULL || resPkt == NULL)
    {
        cout << "[线程任务][视频列表] 获取共享内存指针失败" << endl;
        return;
    }

    // 2. 写请求
    while (reqPkt->usedFlag == 1)
    {
        usleep(1000);
    }

    ShmPacket req;
    memset(&req, 0, sizeof(req));
    req.clientfd = d->clientfd;
    req.h = d->h;
    memcpy(req.body, &(d->body), sizeof(videoList));

    *reqPkt = req;
    reqPkt->usedFlag = 1;

    // 3. 等后置返回
    while (resPkt->usedFlag == 0)
    {
        usleep(1000);
    }

    ShmPacket resp;
    memset(&resp, 0, sizeof(resp));
    resp = *resPkt;
    resPkt->usedFlag = 0;

    // 4. 解析 FEEDLIST
    FEEDLIST fl;
    memset(&fl, 0, sizeof(fl));

    if (resp.h.length == (int)sizeof(FEEDLIST))
    {
        memcpy(&fl, resp.body, sizeof(FEEDLIST));
    }
    else
    {
        cout << "[线程任务][视频列表] 返回包长度异常 resp.h.length = "
            << resp.h.length << endl;

        // 简单兜底：page/count 都置 0，不影响客户端解析
        fl.page = 0;
        fl.totalPage = 0;
        fl.count = 0;
        memset(fl.account, 0, sizeof(fl.account));
    }

    // 5. 回包给客户端
    head resHead;
    memset(&resHead, 0, sizeof(resHead));
    resHead.type = 4;                 // 视频列表返回
    resHead.length = sizeof(FEEDLIST);

    int fd = d->clientfd;

    int w1 = write(fd, &resHead, sizeof(resHead));
    if (w1 <= 0)
    {
        cout << "[线程任务][视频列表] 发送 head 失败" << endl;
        return;
    }

    int w2 = write(fd, &fl, sizeof(fl));
    if (w2 <= 0)
    {
        cout << "[线程任务][视频列表] 发送 body 失败" << endl;
        return;
    }

    cout << "[线程任务][视频列表] 已将结果返回给客户端，page = "
        << fl.page << " / " << fl.totalPage
        << " count = " << fl.count << endl;
}
