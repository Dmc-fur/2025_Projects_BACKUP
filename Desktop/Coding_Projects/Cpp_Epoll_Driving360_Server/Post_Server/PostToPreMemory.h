#pragma once
#include "SharedMemory.h"

// 这块共享内存用于 后置 -> 前置
class PostToPreMemory
{
public:
    PostToPreMemory();

    bool init();
    ShmPacket* getPacket();

private:
    SharedMemory m_shm;
};
