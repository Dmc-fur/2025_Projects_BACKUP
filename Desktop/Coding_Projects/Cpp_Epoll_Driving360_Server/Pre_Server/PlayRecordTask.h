#pragma once

#include "BaseTask.h"
#include "protocol.h"
#include "PreToPostMemory.h"
#include "PostToPreMemory.h"
#include "ShmPacket.h"

#include <unistd.h>   // usleep
#include <string.h>
#include <iostream>

using namespace std;

// 播放记录上传任务用到的参数
struct PlayRecordTaskData
{
    int clientfd;       // 对应的客户端 fd
    head h;             // 原始 head
    playbackRecord body; // 播放记录请求体
};

// 播放记录上传任务
class PlayRecordTask : public BaseTask
{
public:
    PlayRecordTask(void* data);

    virtual void work();  // 具体要做的事情
};
