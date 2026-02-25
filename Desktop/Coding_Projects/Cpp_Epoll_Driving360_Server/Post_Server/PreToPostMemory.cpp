#include "PreToPostMemory.h"

PreToPostMemory::PreToPostMemory()
{
}

bool PreToPostMemory::init()
{
    // 这里的 path 和 projId 必须在前置 / 后置两个工程里保持一致
    const char* path = "/tmp";
    int projId = 11; // 和 PostToPreMemory 用不同的 projId

    return m_shm.init(path, projId);
}

ShmPacket* PreToPostMemory::getPacket()
{
    return m_shm.getPacket();
}
