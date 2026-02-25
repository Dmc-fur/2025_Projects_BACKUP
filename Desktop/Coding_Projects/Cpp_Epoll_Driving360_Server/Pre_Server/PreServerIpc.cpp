#include "PreServerIpc.h"
#include <string.h>
#include <unistd.h>

PreToPostMemory PreServerIpc::m_preToPost;
PostToPreMemory PreServerIpc::m_postToPre;
pthread_mutex_t PreServerIpc::m_mutex = PTHREAD_MUTEX_INITIALIZER;
bool PreServerIpc::m_inited = false;

bool PreServerIpc::init()
{
    if (m_inited)
    {
        return true;
    }

    bool ok1 = m_preToPost.init();
    bool ok2 = m_postToPre.init();

    if (!ok1 || !ok2)
    {
        std::cout << "[PreServerIpc] 共享内存初始化失败" << std::endl;
        return false;
    }

    m_inited = true;
    return true;
}

bool PreServerIpc::sendAndWait(const ShmPacket& req, ShmPacket& resp)
{
    if (!m_inited)
    {
        std::cout << "[PreServerIpc] 尚未初始化" << std::endl;
        return false;
    }

    pthread_mutex_lock(&m_mutex);

    ShmPacket* preToPost = m_preToPost.getPacket();
    ShmPacket* postToPre = m_postToPre.getPacket();

    // 等请求槽空出来
    while (preToPost->usedFlag == 1)
    {
        usleep(1000);
    }

    // 写请求数据
    *preToPost = req;
    preToPost->usedFlag = 1;

    // 等后置写回响应
    while (postToPre->usedFlag == 0)
    {
        usleep(1000);
    }

    resp = *postToPre;
    postToPre->usedFlag = 0;

    // 这条是共享内存方向上的提示：后置 -> 前置
    cout << "[后->前] clientfd = " << resp.clientfd << endl
        << "\t数据内容: type = " << resp.h.type << ", length = " << resp.h.length << endl;

    pthread_mutex_unlock(&m_mutex);
    return true;
}
