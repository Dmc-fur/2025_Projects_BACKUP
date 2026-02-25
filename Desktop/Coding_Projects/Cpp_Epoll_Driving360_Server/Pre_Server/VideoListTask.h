// Pre_Server / VideoListTask.h
#pragma once

#include "BaseTask.h"
#include "protocol.h"
#include "PreToPostMemory.h"
#include "PostToPreMemory.h"
#include "ShmPacket.h"

#include <unistd.h>
#include <string.h>
#include <iostream>

using namespace std;

// 视频列表查询任务用到的参数
struct VideoListTaskData
{
    int clientfd;      // 对应的客户端 fd
    head h;            // 原始 head
    videoList body;    // 视频列表查询请求体
};

// 视频列表查询任务
class VideoListTask : public BaseTask
{
public:
    VideoListTask(void* data);

    virtual void work();
};
