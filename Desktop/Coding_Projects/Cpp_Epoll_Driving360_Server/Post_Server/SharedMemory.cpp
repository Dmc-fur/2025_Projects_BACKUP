#include "SharedMemory.h"
#include <string.h>
#include <errno.h>

SharedMemory::SharedMemory()
{
    m_key = -1;
    m_shmid = -1;
    m_packet = NULL;
}

SharedMemory::~SharedMemory()
{
    detach();
}

bool SharedMemory::init(const char* path, int projId)
{
    m_key = ftok(path, projId);
    if (m_key == -1)
    {
        cout << "[SharedMemory] ftok 失败, path = " << path
            << " projId = " << projId
            << " errno = " << errno << endl;
        return false;
    }

    // 只存放一个 ShmPacket，大小按结构体来
    size_t size = sizeof(ShmPacket);

    m_shmid = shmget(m_key, size, IPC_CREAT | 0666);
    if (m_shmid == -1)
    {
        cout << "[SharedMemory] shmget 失败, key = " << m_key
            << " errno = " << errno << endl;
        return false;
    }

    void* addr = shmat(m_shmid, NULL, 0);
    if (addr == (void*)-1)
    {
        cout << "[SharedMemory] shmat 失败, shmid = " << m_shmid
            << " errno = " << errno << endl;
        m_packet = NULL;
        return false;
    }

    m_packet = (ShmPacket*)addr;

    // 第一次使用时简单清零一下，避免脏数据
    // 如果另一端已经在用，就不去破坏里面的内容
    if (m_packet->usedFlag != 0 && m_packet->usedFlag != 1)
    {
        memset(m_packet, 0, sizeof(ShmPacket));
    }

    return true;
}

ShmPacket* SharedMemory::getPacket()
{
    return m_packet;
}

void SharedMemory::detach()
{
    if (m_packet != NULL)
    {
        shmdt((void*)m_packet);
        m_packet = NULL;
    }
}
