#pragma once
#include "PreToPostMemory.h"
#include "PostToPreMemory.h"
#include "ShmPacket.h"
#include <pthread.h>
#include <iostream>

// 前置服务器这边用的 IPC 工具，把两块共享内存包一下
class PreServerIpc
{
public:
    // 程序启动时先调一次
    static bool init();

    // 发送一个请求到后置，并阻塞等到响应
    static bool sendAndWait(const ShmPacket& req, ShmPacket& resp);

private:
    static PreToPostMemory m_preToPost;  // 前置 -> 后置
    static PostToPreMemory m_postToPre;  // 后置 -> 前置
    static pthread_mutex_t m_mutex;      // 只允许一个线程同时走 IPC
    static bool            m_inited;
};
