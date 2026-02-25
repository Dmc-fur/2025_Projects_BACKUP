#pragma once
#include <sys/ipc.h>
#include <sys/shm.h>
#include <stddef.h>
#include <iostream>
#include "ShmPacket.h"
using namespace std;

// 封装一段共享内存，只存放一个 ShmPacket
class SharedMemory
{
public:
    SharedMemory();
    ~SharedMemory();

    // path 和 projId 要和另一端保持一致
    bool init(const char* path, int projId);

    // 返回共享内存里的数据指针
    ShmPacket* getPacket();

    // 进程退出时分离
    void detach();

private:
    key_t      m_key;
    int        m_shmid;
    ShmPacket* m_packet;
};
