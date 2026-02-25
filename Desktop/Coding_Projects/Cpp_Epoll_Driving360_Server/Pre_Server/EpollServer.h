#pragma once
#include "CTcpServer.h"
#include "CThreadPool.h"
#include "protocol.h"

#include "ChildTask.h"
#include "RegTask.h"
#include "VCodeTask.h"
#include "ImageUploadManager.h"
#include "ImageSaveSender.h"
#include "CRCUtil.h"
#include "ImageListTask.h"
#include "PlayRecordTask.h"
#include "VideoListTask.h"
#include "VideoTask.h"

#include <sys/epoll.h>
#include <iostream>
#include <string.h>
#include <map>      // 用于管理每个客户端 fd 的缓冲区
#include <string>   // 使用 std::string 作为接收缓冲
#include <ctime>               // 用于生成当前时间
#include <stdlib.h>
using namespace std;

class EpollServer
{
public:
    EpollServer(unsigned short port, int type, int epollSize = 5);
    ~EpollServer();

    void initEpoll();
    void start();

private:
    // ================== 网络相关成员 ==================
    CTcpServer* tcp;
    int epollfd;                 // epoll 红黑树头结点
    int epollwaitNum;            // 事件列表发生事件的 fd 数量
    int epollSize;
    struct epoll_event epollevent;
    int acceptfd;
    char resbuf[100];            // 单次 read 的临时接收缓冲区（真正的粘包处理放在 recvBufs 里）

    // ================== 线程池 ==================
    CThreadPool* threadPool;

    // ================== 每个客户端的接收缓冲区 ==================
// key：clientfd；value：该 fd 未拆完的字节流
    map<int, string> recvBufs;

    // ================== 心跳相关 ==================
    struct HeartbeatInfo
    {
        string account;   // 这个 fd 对应的账号
        time_t lastTime;  // 最近一次收到心跳的时间戳（time_t）
    };

    // key：clientfd
    map<int, HeartbeatInfo> m_heartMap;

    // 上一次做心跳检测的时间
    time_t m_lastHeartbeatCheck;

    // 心跳检测相关常量（单位：秒）
    static const int HEARTBEAT_CHECK_INTERVAL_SEC; // 每隔多久遍历一次 heartMap，例如 600 秒
    static const int HEARTBEAT_TIMEOUT_SEC;        // 多久没收到心跳判定为掉线，例如 600 秒

    // ================== 内部工具函数 ==================
    // 专门负责：把某一个 fd 的数据追加到缓存，然后在缓存上循环拆包，再丢给线程池
    void handleReadEvent(int clientfd, char* buf, int len);

    // 定期检查 m_heartMap，把超时的客户端踢下线
    void checkHeartbeat();

};
