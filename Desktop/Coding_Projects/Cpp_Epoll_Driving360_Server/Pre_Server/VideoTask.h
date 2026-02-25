// VideoTask.h
#pragma once

#include <iostream>
#include <string.h>
using namespace std;

#include "BaseTask.h"
#include "protocol.h"

// 视频上传任务的数据
typedef struct videoUploadTaskData
{
    int        clientfd;   // 客户端 fd
    head       h;          // 请求 head
    VIDEOUPLOAD body;      // 请求体
} VideoUploadTaskData;

// 视频上传任务类
class VideoUploadTask : public BaseTask
{
public:
    VideoUploadTask(void* data);
    virtual ~VideoUploadTask();

    // 线程池里真正干活的函数
    virtual void work();
};
