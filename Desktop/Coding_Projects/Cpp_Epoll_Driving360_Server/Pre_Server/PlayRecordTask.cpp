#include "PlayRecordTask.h"

PlayRecordTask::PlayRecordTask(void* data)
    : BaseTask(data){
    // BaseTask 里已经把 data 拷贝进了自己的缓冲区
}

void PlayRecordTask::work()
{
    // 把 BaseTask 里的 data 还原成结构体
    PlayRecordTaskData* d = (PlayRecordTaskData*)this->data;
    if (d == NULL)
    {
        cout << "[线程任务][播放记录] 任务数据为空" << endl;
        return;
    }

    cout << "[线程任务][播放记录] 收到账号 = " << d->body.account
        << " 视频名 = " << d->body.name
        << " frame = " << d->body.frame
        << " clientfd = " << d->clientfd << endl;

    // 1. 连接共享内存
    PreToPostMemory preToPost;
    PostToPreMemory postToPre;

    if (!preToPost.init() || !postToPre.init())
    {
        cout << "[线程任务][播放记录] 共享内存初始化失败" << endl;
        return;
    }

    ShmPacket* reqPkt = preToPost.getPacket();
    ShmPacket* resPkt = postToPre.getPacket();

    if (reqPkt == NULL || resPkt == NULL)
    {
        cout << "[线程任务][播放记录] 获取共享内存指针失败" << endl;
        return;
    }

    // 2. 往 Pre->Post 的共享内存里写请求
    while (reqPkt->usedFlag == 1)
    {
        usleep(1000);
    }

    ShmPacket req;
    memset(&req, 0, sizeof(req));
    req.clientfd = d->clientfd;
    req.h = d->h;
    memcpy(req.body, &(d->body), sizeof(playbackRecord));

    *reqPkt = req;
    reqPkt->usedFlag = 1;

    // 3. 等后置处理完，从 Post->Pre 共享内存读回响应
    while (resPkt->usedFlag == 0)
    {
        usleep(1000);
    }

    ShmPacket resp;
    memset(&resp, 0, sizeof(resp));
    resp = *resPkt;
    resPkt->usedFlag = 0;

    // 4. 从 resp 里解析 FEEDVIDEO
    FEEDVIDEO fb;
    memset(&fb, 0, sizeof(fb));

    if (resp.h.length == (int)sizeof(FEEDVIDEO))
    {
        memcpy(&fb, resp.body, sizeof(FEEDVIDEO));
    }
    else
    {
        cout << "[线程任务][播放记录] 返回包长度异常 resp.h.length = "
            << resp.h.length << endl;
        fb.type = 2;
        strncpy(fb.msg, "play record error", sizeof(fb.msg) - 1);
    }

    // 5. 把结果回给客户端
    head resHead;
    memset(&resHead, 0, sizeof(resHead));
    resHead.type = 7;                 // 播放记录上传返回
    resHead.length = sizeof(FEEDVIDEO);

    int fd = d->clientfd;

    int w1 = write(fd, &resHead, sizeof(resHead));
    if (w1 <= 0)
    {
        cout << "[线程任务][播放记录] 发送 head 失败" << endl;
        return;
    }

    int w2 = write(fd, &fb, sizeof(fb));
    if (w2 <= 0)
    {
        cout << "[线程任务][播放记录] 发送 body 失败" << endl;
        return;
    }

    cout << "[线程任务][播放记录] 已将结果返回给客户端，msg = "
        << fb.msg << endl;
}
