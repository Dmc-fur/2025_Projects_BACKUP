#pragma once

#include "BaseTask.h"
#include "protocol.h"
#include "ShmPacket.h"
#include "PreServerIpc.h"

// 图片列表任务需要的参数：clientfd + 请求体
typedef struct ImageListTaskData
{
    int       clientfd;
    IMAGELIST body;
}ImageListTaskData;

// 线程池里真正干活的任务类
class ImageListTask : public BaseTask
{
public:
    ImageListTask(void* data);
    virtual void work();
};
