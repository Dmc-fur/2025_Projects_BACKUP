#pragma once
#include "SharedMemory.h"

// 这块共享内存用于 前置 -> 后置
class PreToPostMemory
{
public:
    PreToPostMemory();

    bool init();           // 内部固定使用同一套 path + projId
    ShmPacket* getPacket();

private:
    SharedMemory m_shm;
};
