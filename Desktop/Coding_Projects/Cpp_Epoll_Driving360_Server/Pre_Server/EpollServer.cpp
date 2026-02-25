#include "EpollServer.h"
using namespace std;

// 静态常量定义（单位：秒）
const int EpollServer::HEARTBEAT_CHECK_INTERVAL_SEC = 300;  // 每 【多少秒】 检测一次
const int EpollServer::HEARTBEAT_TIMEOUT_SEC = 300;  // 【多少秒】未收到心跳则视为掉线

EpollServer::EpollServer(unsigned short port, int type, int epollSize)
{
    this->tcp = new CTcpServer(port, type);
    this->epollSize = epollSize;
    this->tcp->work();  // 搭建基础网络：socket + bind + listen
    initEpoll();        // 初始化 epoll，把 socketfd 挂到红黑树上

    threadPool = new CThreadPool(10); // 创建线程池

    m_lastHeartbeatCheck = 0;         // 还没做过心跳检测
}

EpollServer::~EpollServer()
{
    delete tcp;
}

void EpollServer::initEpoll()
{
    this->epollfd = epoll_create(this->epollSize);
    bzero(&this->epollevent, sizeof(this->epollevent));
    this->epollevent.data.fd = this->tcp->getSocketfd();
    this->epollevent.events = EPOLLIN;
    epoll_ctl(this->epollfd, EPOLL_CTL_ADD, this->tcp->getSocketfd(), &this->epollevent);
}



void EpollServer::start()
{
    struct epoll_event epolleventArray[this->epollSize];
    int res = 0;

    while (true)
    {
        cout << "\t\t[事件等待中]epoll wait----epoll开始等待事件发生（最长每15s输出一次该默认信息）" << endl;
        this->epollwaitNum = epoll_wait(this->epollfd, epolleventArray, this->epollSize, 15000);

        if (this->epollwaitNum < 0)
        {
            // 这里打印错误，但为了稳定，不直接 return
            perror("epoll_wait error");
            continue;   // 继续下一轮 epoll_wait
        }

        // 一次 epoll_wait 可能返回多个就绪 fd，逐个处理
        for (int i = 0; i < this->epollwaitNum; i++)
        {
            int curfd = epolleventArray[i].data.fd;

            // ===================== 步骤 1：有新客户端连接 =====================
            if (curfd == this->tcp->getSocketfd())
            {
                this->acceptfd = accept(this->tcp->getSocketfd(), NULL, NULL);
                if (this->acceptfd < 0)
                {
                    perror("accept error");
                    continue;
                }

                cout << "[新的连接] 有客户端连接访问 acceptfd = " << this->acceptfd << endl;

                bzero(&this->epollevent, sizeof(this->epollevent));
                this->epollevent.data.fd = this->acceptfd;
                this->epollevent.events = EPOLLIN;   // 关注“可读事件”
                epoll_ctl(this->epollfd, EPOLL_CTL_ADD, this->acceptfd, &this->epollevent);

                // 新连接的接收缓冲区，先让 map 默认生成一个空 string 即可
                recvBufs[this->acceptfd] = "";
            }
            // ===================== 步骤 2：某个已连接客户端有数据可读 =====================
            else if (epolleventArray[i].events & EPOLLIN)   //检查当前发生的这个事件，是否包含‘可读’（Read）事件
            // EPOLLIN 是一个宏（Macro），对应二进制的某一位（通常是第 1 位，值是 1）。它专门代表 “数据可读”（Input）
            //只要客户端发了数据过来，或者断开了连接（发了 FIN 包），这个标志位就会被置为 1。
            //& (按位与运算)只有当.events 里对应的 EPOLLIN 那一位是 1 时，结果才不为 0
            // 
            //也就是： "如果这个事件不仅发生了，而且是因为【有数据可读】才发生的"，那么我就去 read() 它。
            {
                cout << "\t[新的事件] 有事件发生，但不是 socketfd， 所以是某个客户端 fd = " << curfd << endl;

                bzero(this->resbuf, sizeof(this->resbuf));
                res = read(curfd, this->resbuf, sizeof(this->resbuf));

                if (res <= 0)
                {
                    // 小于等于 0，统一当成“客户端断开或者出错”
                    if (res < 0)
                    {
                        perror("read error");
                    }
                    cout << "\t[新的事件] 客户端掉线，删除这个用户，fd = " << curfd << endl;

                    // 从 epoll 红黑树中删除
                    bzero(&this->epollevent, sizeof(this->epollevent));
                    this->epollevent.data.fd = curfd;
                    this->epollevent.events = EPOLLIN;
                    epoll_ctl(this->epollfd, EPOLL_CTL_DEL, curfd, &this->epollevent);

                    close(curfd);

                    // 同时清理该 fd 对应的接收缓冲区，防止 map 越积越多
                    recvBufs.erase(curfd);

                    // 清理该 fd 对应的心跳信息
                    m_heartMap.erase(curfd);

                    continue;   // 继续处理 epoll 列表里的下一个 fd
                }

                // ================== 读到正常数据，交给内部函数解析（带粘包处理） ==================
                cout << "\t[新的事件] 读到数据长度 res = " << res << endl;
                handleReadEvent(curfd, this->resbuf, res);
            }
        }
        // 每一轮 epoll_wait 结束做一次心跳检查（内部 10 分钟才真正扫一次）
        checkHeartbeat();
    }
}





// 这个函数负责：
// 1. 把本次 read 到的数据追加到该 fd 的接收缓冲区（字节流）
// 2. 在“完整缓冲区”上循环拆包：[head][body][head][body]...
// 3. 根据 head.type 创建任务，丢给线程池

void EpollServer::handleReadEvent(int clientfd, char* buf, int len)
{
    // 1. 先把本次读到的 len 字节，追加到该 fd 对应的缓存中
    string& cache = recvBufs[clientfd];  // 如果 key 不存在，map 会自动创建一个空 string
    cache.append(buf, len);

    cout << "\t[Length] 当前 fd = " << clientfd << " 的缓存总长度 = " << cache.size() << endl;

    // 2. 在缓存上循环拆包，解决“拆包 / 粘包”问题
    while (true)
    {
        // 2.1 至少要能放下一个 head
        if (cache.size() < sizeof(head))
        {
            // head 都不完整，什么都做不了，等下次数据
            cout << "\t[Waiting] 缓存不足一个 head，等待更多数据" << endl;
            break;
        }

        // 2.2 先从缓存的开头解析出一个 head（注意：此时不从 socket 读，而是从 cache 读）
        head h;
        memset(&h, 0, sizeof(h));
        memcpy(&h, cache.data(), sizeof(h));

        cout << " [解析] head: \t type = " << h.type
            << "\tlength = " << h.length << endl;

        // 简单检查，防止 length 被解析成非常离谱的值（协议错乱时可以清空缓存）
        if (h.length < 0 || h.length > 1024 * 1024)
        {
            cout << "\t[ERROR] head.length 异常（可能协议错乱），清空该 fd 缓存" << endl;
            cache.clear();
            break;
        }

        // 2.3 计算一个完整包需要的总长度
        int needLen = sizeof(head) + h.length;
        if ((int)cache.size() < needLen)
        {
            // 数据还不够一个完整包，先不动，等待下次 read 补齐
            cout << "\t[Waiting] 缓存不足一个完整包，等待更多数据。needLen = "
                << needLen << " 当前 cache.size = " << cache.size() << endl;
            break;
        }

        // 2.4 现在缓存里至少有一个完整包：[head][body][...可能还有后续数据...]
        const char* bodyPtr = cache.data() + sizeof(head);


        // =========================== 根据 h.type 判断业务 ===========================
        if (h.type == 1)   // 登录
        {
            if (h.length != (int)sizeof(login))
            {
                cout << "\t[ERROR] head.length 与 login 结构体大小不匹配，丢弃整个缓存以避免错位" << endl;
                cache.erase(0, needLen); // 丢掉这一帧，防止死循环
                continue;
            }

            login req;
            memset(&req, 0, sizeof(req));
            memcpy(&req, bodyPtr, sizeof(req));

            cout << "[登录请求] account = " << req.account
                << " pwd = " << req.pwd << endl;

            // 创建任务数据，丢给线程池
            LoginTaskData taskData;
            taskData.clientfd = clientfd;
            taskData.h = h;
            taskData.body = req;

            // BaseTask 内部有 char data[1000]，构造函数会把 taskData 拷贝进去
            BaseTask* task = new ChildTask((void*)&taskData);
            this->threadPool->pushTask(task);
        }
        else if (h.type == 2) // 注册
        {
            if (h.length != (int)sizeof(regist))
            {
                cout << "\t[ERROR] head.length 与 regist 结构体大小不匹配，丢弃这一帧数据" << endl;
                cache.erase(0, needLen);
                continue;
            }

            regist req;
            memset(&req, 0, sizeof(req));
            memcpy(&req, bodyPtr, sizeof(req));

            cout << "[注册请求] account = " << req.account
                << " pwd = " << req.pwd
                << " nickname = " << req.nickname << endl;

            // 创建注册任务数据，丢给线程池
            RegTaskData taskData;
            taskData.clientfd = clientfd;
            taskData.h = h;
            taskData.body = req;

            BaseTask* task = new RegTask((void*)&taskData);
            this->threadPool->pushTask(task);
        }
        else if (h.type == 9) // 获取短信验证码
        {
            if (h.length != (int)sizeof(VCODE))
            {
                cout << "\t[ERROR] head.length 与 VCODE 结构体大小不匹配，丢弃这一帧数据" << endl;
                cache.erase(0, needLen);
                continue;
            }

            VCODE req;
            memset(&req, 0, sizeof(req));
            memcpy(&req, bodyPtr, sizeof(req));

            cout << "[验证码请求] account = " << req.account << endl;

            VCodeTaskData taskData;
            taskData.clientfd = clientfd;
            taskData.h = h;
            taskData.body = req;

            BaseTask* task = new VCodeTask((void*)&taskData);
            this->threadPool->pushTask(task);
        }
        else if (h.type == 3)   // 图片相关（上传 / 文件发送完成）
        {
            // ========= 3.1 普通图片分片上传 =========
            if (h.length == (int)sizeof(IMAGEUPLOAD))
            {
                IMAGEUPLOAD img;
                memset(&img, 0, sizeof(img));
                // 从 bodyPtr，而不是 data，拷贝包体
                memcpy(&img, bodyPtr, sizeof(IMAGEUPLOAD));


                // --------- 对图片分片做 CRC 校验（如果头里带了 CRC）---------
                if (h.CRC[0] != '\0')
                {
                    unsigned short crcRecv = (unsigned short)CRCUtil::bytesToCrc16(h.CRC);
                    unsigned short crcCalc = CRCUtil::calculateCRC16( (const unsigned char*)&img, sizeof(IMAGEUPLOAD) );

                    if (crcRecv != crcCalc)
                    {
                        cout << "[图片上传 - CRC] CRC 校验失败，丢弃本帧数据 name=" << img.name
                            << " account=" << img.account
                            << " index=" << img.index << "/" << (img.totalNum - 1)
                            << " recv=" << crcRecv << " calc=" << crcCalc << endl;

                        // 丢掉这一帧，避免错位
                        cache.erase(0, needLen);
                        continue;
                    }
                }


                cout << "[图片上传] name=" << img.name
                    << " account=" << img.account
                    << " index=" << img.index << "/" << (img.totalNum - 1)
                    << " currentLen=" << img.currentLen
                    << " totalLen=" << img.totalLen
                    << endl;

                // 交给 ImageUploadManager 做分片缓存
                ImageUploadManager::instance().addChunk(img);
            }
            // ========= 3.2 文件发送完成确认 =========
            else if (h.length == (int)sizeof(FILEEND))
            {
                FILEEND fe;
                memset(&fe, 0, sizeof(fe));
                // 同样从 bodyPtr 拷贝 FILEEND 结构体
                memcpy(&fe, bodyPtr, sizeof(FILEEND));


                // --------- 对 FILEEND 做 CRC 校验（如果头里带了 CRC）---------
                if (h.CRC[0] != '\0')
                {
                    unsigned short crcRecv = (unsigned short)CRCUtil::bytesToCrc16(h.CRC);
                    unsigned short crcCalc = CRCUtil::calculateCRC16(
                        (const unsigned char*)&fe, sizeof(FILEEND) );
                    if (crcRecv != crcCalc)
                    {
                        cout << "[图片 FILEEND] CRC 校验失败，丢弃本帧数据 filename=" << fe.filename
                            << " username=" << fe.username
                            << " recv=" << crcRecv << " calc=" << crcCalc << endl;
                        cache.erase(0, needLen);
                        continue;
                    }
                }


                vector<int> missing;
                string serverPath;
                
                bool ok = ImageUploadManager::instance().onFileEnd(fe, missing, serverPath);    //是否完整

                // --------- 情况 A：不完整，有缺片，需要让客户端重传 ----------
                if (!ok && !missing.empty())
                {
                    // 构造“缺片索引列表”，发回给客户端
                    IMAGEREUPLOAD reup;
                    memset(&reup, 0, sizeof(reup));
                    strncpy(reup.name, fe.filename, sizeof(reup.name) - 1);

                    // 默认全部置为 -1
                    for (int i = 0; i < 200; ++i)
                    {
                        reup.index[i] = -1;
                    }

                    int n = (int)missing.size();
                    if (n > 200) n = 200;
                    for (int i = 0; i < n; ++i)
                    {
                        reup.index[i] = missing[i];
                    }

                    head resHead;
                    memset(&resHead, 0, sizeof(resHead));
                    resHead.type = 3;                      // 统一用 3
                    resHead.length = sizeof(IMAGEREUPLOAD);  // 包体长度

                    char sendBuf[sizeof(head) + sizeof(IMAGEREUPLOAD)];
                    memcpy(sendBuf, &resHead, sizeof(head));
                    memcpy(sendBuf + sizeof(head), &reup, sizeof(IMAGEREUPLOAD));

                    int ret = send(clientfd, sendBuf, sizeof(sendBuf), 0);
                    if (ret <= 0)
                    {
                        perror("[EpollServer] send IMAGEREUPLOAD failed");
                    }
                    else
                    {
                        cout << "[图片重传请求] 已发送，缺失分片数量 = "
                            << missing.size() << endl;
                    }
                }
                // --------- 情况 B：已经完整 & 合并成功 ----------
                else if (ok)
                {
                    cout << "[图片上传完成] username=" << fe.username
                        << " filename=" << fe.filename << endl;
                    cout << "  clientPath=" << fe.path << endl;
                    cout << "  serverPath=" << serverPath << endl;

                    // ==== 告诉客户端“拼合成功” ====
                    FILESUCCESS succ;
                    memset(&succ, 0, sizeof(succ));
                    strncpy(succ.filename, fe.filename, sizeof(succ.filename) - 1);
                    succ.flag = 1;

                    head resHead;
                    memset(&resHead, 0, sizeof(resHead));
                    resHead.type = 3;
                    resHead.length = sizeof(FILESUCCESS);

                    char sendBuf[sizeof(head) + sizeof(FILESUCCESS)];
                    memcpy(sendBuf, &resHead, sizeof(head));
                    memcpy(sendBuf + sizeof(head), &succ, sizeof(FILESUCCESS));

                    int ret = send(clientfd, sendBuf, sizeof(sendBuf), 0);
                    if (ret <= 0)
                    {
                        cout << "[EpollServer] 发送 FILESUCCESS 失败, clientfd = "
                            << clientfd << endl;
                    }

                    // ==== 组装 MERGESAVE，通过消息队列发给后置服务器 ====
                    MERGESAVE meta;
                    memset(&meta, 0, sizeof(meta));

                    meta.mtype = 1;   // 统一用 1，当普通消息处理

                    // 基本信息
                    strncpy(meta.name, fe.filename, sizeof(meta.name) - 1);
                    strncpy(meta.account, fe.username, sizeof(meta.account) - 1);

                    // 上传时间，用当前服务器时间
                    time_t now = time(NULL);
                    struct tm* ptm = localtime(&now);
                    if (ptm != NULL)
                    {
                        strftime(meta.date, sizeof(meta.date),
                            "%Y-%m-%d %H:%M:%S", ptm);
                    }

                    // 路径：服务器实际保存路径 + 客户端路径
                    strncpy(meta.server_path, serverPath.c_str(),
                        sizeof(meta.server_path) - 1);
                    strncpy(meta.client_path, fe.path,
                        sizeof(meta.client_path) - 1);

                    bool sendOk = ImageSaveSender::instance().send(meta);
                    if (!sendOk)
                    {
                        cout << "[EpollServer] 发送 MERGESAVE 到消息队列失败" << endl;
                    }
                }
                // --------- 情况 C：失败但 missing 也为空，可能是写盘错误 ----------
                else
                {
                    cout << "[EpollServer] FILEEND 处理失败，且 missing 为空，可能是写盘错误" << endl;
                }
            }
            else
            {
                cout << "[EpollServer] 未知的 type=3 包，length = "
                    << h.length << endl;
            }
        }
        else if (h.type == 10) // 图片列表查询
        {
            if (h.length != (int)sizeof(IMAGELIST))
            {
                cout << "head.length 与 IMAGELIST 结构体大小不匹配，丢弃这一帧数据" << endl;
                cache.erase(0, needLen);
                continue;
            }

            IMAGELIST req;
            memset(&req, 0, sizeof(req));
            memcpy(&req, bodyPtr, sizeof(req));

            cout << "[图片列表请求] account = " << req.account
            << " page = " << req.page << endl;

            // 组装任务数据，交给线程池里的 ImageListTask 去处理
            ImageListTaskData taskData;
            taskData.clientfd = clientfd;
            taskData.body = req;

            BaseTask* task = new ImageListTask((void*)&taskData);
            this->threadPool->pushTask(task);
        }
        else if (h.type == 7) // 播放记录上传
        {
            if (h.length != (int)sizeof(playbackRecord))
            {
                cout << "head.length 与 playbackRecord 结构体大小不匹配，丢弃这一帧数据" << endl;
                cache.erase(0, needLen);
                continue;
            }

            playbackRecord req;
            memset(&req, 0, sizeof(req));
            memcpy(&req, bodyPtr, sizeof(req));

            cout << "[播放记录上传] account = " << req.account
                << " name = " << req.name
                << " frame = " << req.frame << endl;

            PlayRecordTaskData taskData;
            taskData.clientfd = clientfd;
            taskData.h = h;
            taskData.body = req;

            BaseTask* task = new PlayRecordTask((void*)&taskData);
            this->threadPool->pushTask(task);
        }
        else if (h.type == 5)   // 5-视频上传
        {
            if (h.length != (int)sizeof(VIDEOUPLOAD))
            {
                cout << "head.length 与 VIDEOUPLOAD 结构体大小不匹配，丢弃这一帧数据" << endl;
                cache.erase(0, needLen);
                continue;
            }

            VIDEOUPLOAD req;
            memset(&req, 0, sizeof(req));
            memcpy(&req, bodyPtr, sizeof(req));

            cout << "[前置][视频上传] 收到请求:" << endl;
            cout << "    account = " << req.account << endl;
            cout << "    name    = " << req.name << endl;
            cout << "    path    = " << req.path << endl;
            cout << "    image   = " << req.imagePath << endl;
            cout << "    frame   = " << req.frame << endl;
            cout << "    date    = " << req.date << endl;
            cout << "    location= " << req.location << endl;
            cout << "    mode    = " << req.mode << endl;

            // 组装任务数据，丢给线程池
            VideoUploadTaskData taskData;
            memset(&taskData, 0, sizeof(taskData));
            taskData.clientfd = clientfd;
            taskData.h = h;
            taskData.body = req;

            BaseTask* task = new VideoUploadTask((void*)&taskData);
            this->threadPool->pushTask(task);
        }
        else if (h.type == 4) // 视频列表查询
        {
            if (h.length != (int)sizeof(videoList))
            {
                cout << "head.length 与 videoList 结构体大小不匹配，丢弃这一帧数据" << endl;
                cache.erase(0, needLen);
                continue;
            }

            videoList req;
            memset(&req, 0, sizeof(req));
            memcpy(&req, bodyPtr, sizeof(req));

            cout << "[视频列表查询] account = " << req.account
                << " page = " << req.page << endl;

            VideoListTaskData taskData;
            taskData.clientfd = clientfd;
            taskData.h = h;
            taskData.body = req;

            BaseTask* task = new VideoListTask((void*)&taskData);
            this->threadPool->pushTask(task);
        }
        else if (h.type == 100) // 心跳包
        {
            if (h.length != (int)sizeof(HEARTBEAT))
            {
                cout << "head.length 与 HEARTBEAT 结构体大小不匹配，丢弃这一帧数据" << endl;
                cache.erase(0, needLen);
                continue;
            }

            HEARTBEAT hb;
            memset(&hb, 0, sizeof(hb));
            memcpy(&hb, bodyPtr, sizeof(hb));

            HeartbeatInfo info;
            info.account = hb.account;
            info.lastTime = time(NULL);

            m_heartMap[clientfd] = info;

            cout << "[心跳包] account = " << info.account
                << " fd = " << clientfd
                << " 更新时间戳 = " << info.lastTime << endl;

            // 心跳包不需要丢给线程池，直接消费掉这一帧即可
            cache.erase(0, needLen);
            continue;
        }
        else
        {
            cout << "暂不支持的请求类型 type = " << h.type
                << "，丢弃这一帧数据" << endl;
            cache.erase(0, needLen);
            continue;
        }

        // 2.5 处理完这一帧之后，把它从缓存中“消费掉”
        cache.erase(0, needLen);

        // while(true) 会继续循环，检查缓存中是否还有下一个完整包
        // 如果没有完整包了，就会在上面的 size 检查处 break
    }
}

void EpollServer::checkHeartbeat()
{
    time_t now = time(NULL);

    // 第一次调用，或者距离上次调用不足 HEARTBEAT_CHECK_INTERVAL_SEC 秒，都先不扫
    if (m_lastHeartbeatCheck != 0 &&
        (now - m_lastHeartbeatCheck) < HEARTBEAT_CHECK_INTERVAL_SEC)
    {
        return;
    }

    m_lastHeartbeatCheck = now;

    if (m_heartMap.empty())
    {
        return;
    }

    // 遍历所有记录，根据最后一次心跳时间判断是否超时
    for (auto it = m_heartMap.begin(); it != m_heartMap.end(); )
    {
        int fd = it->first;
        const HeartbeatInfo& info = it->second;

        time_t diff = now - info.lastTime;

        if (diff > HEARTBEAT_TIMEOUT_SEC)
        {
            cout << "[心跳检测] 客户端超时，fd = " << fd
                << " account = " << info.account
                << " 已超过 " << HEARTBEAT_TIMEOUT_SEC
                << " 秒未发送心跳，踢下线" << endl;

            // 从 epoll 红黑树中删除
            bzero(&this->epollevent, sizeof(this->epollevent));
            this->epollevent.data.fd = fd;
            this->epollevent.events = EPOLLIN;
            epoll_ctl(this->epollfd, EPOLL_CTL_DEL, fd, &this->epollevent);

            // 关闭 socket
            close(fd);

            // 清理接收缓冲区、心跳记录
            recvBufs.erase(fd);
            auto eraseIt = it++;
            m_heartMap.erase(eraseIt);
        }
        else
        {
            ++it;
        }
    }
}
