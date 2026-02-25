#include "PostToPreMemory.h"

PostToPreMemory::PostToPreMemory()
{
}

bool PostToPreMemory::init()
{
    // 这里的 path 和 projId 必须在前置 / 后置两个工程里保持一致
    const char* path = "/tmp";
    int projId = 22; // 和 PreToPostMemory 用不同的 projId

    return m_shm.init(path, projId);
}

ShmPacket* PostToPreMemory::getPacket()
{
    return m_shm.getPacket();
}
