#include <iostream>
#include <cstring>

#include "DBConnect.h"
#include "VideoInfoOp.h"
#include "protocol.h"   // 里面有 VIDEOLIST / FEEDLIST / VIDEO 的定义

using namespace std;

int main()
{
    // 1. 连接数据库（参数要和你 Post_Server/main.cpp 保持一致）
    DBConnect db;
    bool ok = db.connectDB(
        "127.0.0.1",      // host
        "root",           // user
        "Password_123",   // password
        "dmc_car_assist", // database
        3306              // port
    );
    if (!ok)
    {
        cout << "[TEST] 连接数据库失败" << endl;
        return -1;
    }
    cout << "[TEST] 数据库连接成功" << endl;

    // 2. 构造 VideoInfoOp
    VideoInfoOp videoOp(&db);

    // 3. 构造请求：账号 18937995223，第一页
    VIDEOLIST req;
    memset(&req, 0, sizeof(req));
    req.page = 1;
    // 注意：account 字段长度以你的 protocol.h 为准，这里用 strncpy 防止越界
    strncpy(req.account, "18937995223", sizeof(req.account) - 1);

    FEEDLIST resp;
    memset(&resp, 0, sizeof(resp));

    // 4. 调用查询函数
    videoOp.queryVideoList(req, resp);

    // 5. 打印结果
    cout << "====================================" << endl;
    cout << "[TEST] 查询账号: " << req.account << endl;
    cout << "[TEST] 当前页: " << resp.page
        << " / 总页数: " << resp.totalPage
        << " / 本页数量: " << resp.count << endl;

    for (int i = 0; i < resp.count; i++)
    {
        const VIDEO& v = resp.video[i];
        cout << "------------------------------------" << endl;
        cout << "第 " << (i + 1) << " 个视频:" << endl;
        cout << "  名称: " << v.name << endl;
        cout << "  总帧数 totalFrame: " << v.totalFrame << endl;
        cout << "  已播放帧 playFrame: " << v.playFrame << endl;
        cout << "  存储路径 path: " << v.path << endl;
        cout << "  封面路径 imagePath: " << v.imagePath << endl;
    }

    cout << "====================================" << endl;
    cout << "[TEST] 查询结束" << endl;

    return 0;
}


//#include <iostream>
//#include <cstring>
//
//#include "DBConnect.h"
//#include "VideoInfoOp.h"
//#include "protocol.h"   // 里面有 VIDEOLIST / FEEDLIST / VIDEO 的定义
//
//using namespace std;
//
//int main()
//{
//    // 1. 连接数据库（参数要和你 Post_Server/main.cpp 保持一致）
//    DBConnect db;
//    bool ok = db.connectDB(
//        "127.0.0.1",      // host
//        "root",           // user
//        "Password_123",   // password
//        "dmc_car_assist", // database
//        3306              // port
//    );
//    if (!ok)
//    {
//        cout << "[TEST] 连接数据库失败" << endl;
//        return -1;
//    }
//    cout << "[TEST] 数据库连接成功" << endl;
//
//    // 2. 构造 VideoInfoOp
//    VideoInfoOp videoOp(&db);
//
//    // 3. 构造请求：账号 18937995223，第一页
//    VIDEOLIST req;
//    memset(&req, 0, sizeof(req));
//    req.page = 1;
//    // 注意：account 字段长度以你的 protocol.h 为准，这里用 strncpy 防止越界
//    strncpy(req.account, "18937995223", sizeof(req.account) - 1);
//
//    FEEDLIST resp;
//    memset(&resp, 0, sizeof(resp));
//
//    // 4. 调用查询函数
//    videoOp.queryVideoList(req, resp);
//
//    // 5. 打印结果
//    cout << "====================================" << endl;
//    cout << "[TEST] 查询账号: " << req.account << endl;
//    cout << "[TEST] 当前页: " << resp.page
//        << " / 总页数: " << resp.totalPage
//        << " / 本页数量: " << resp.count << endl;
//
//    for (int i = 0; i < resp.count; i++)
//    {
//        const VIDEO& v = resp.video[i];
//        cout << "------------------------------------" << endl;
//        cout << "第 " << (i + 1) << " 个视频:" << endl;
//        cout << "  名称: " << v.name << endl;
//        cout << "  总帧数 totalFrame: " << v.totalFrame << endl;
//        cout << "  已播放帧 playFrame: " << v.playFrame << endl;
//        cout << "  存储路径 path: " << v.path << endl;
//        cout << "  封面路径 imagePath: " << v.imagePath << endl;
//    }
//
//    cout << "====================================" << endl;
//    cout << "[TEST] 查询结束" << endl;
//
//    return 0;
//}



//#include <iostream>
//#include <string>
//#include <string.h>
//#include <sys/socket.h>
//#include <arpa/inet.h>
//#include <unistd.h>
//
//#include "protocol.h"
//
//using namespace std;
//
//// 为了测试方便，这里也用一个常量定义心跳间隔（秒）
//// 真正连服务器测试 60 就行，如果只是想看 log，可以先改成 5
//const int HEARTBEAT_INTERVAL = 60;
//
//int main()
//{
//    // 1. 让你输入账号，用来填 HEARTBEAT.account
//    string accountStr;
//    cout << "请输入账号（和客户端登录用的账号一致）: ";
//    cin >> accountStr;
//
//    if (accountStr.size() >= 20)
//    {
//        cout << "账号长度太长了，请控制在 19 个字符以内。" << endl;
//        return 0;
//    }
//
//    // 2. 连接前置服务器（你的公网 IP + 10001）
//    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
//    if (sockfd < 0)
//    {
//        perror("socket error");
//        return 1;
//    }
//
//    sockaddr_in servAddr;
//    memset(&servAddr, 0, sizeof(servAddr));
//    servAddr.sin_family = AF_INET;
//    servAddr.sin_port = htons(10001);
//    servAddr.sin_addr.s_addr = inet_addr("39.101.75.151");  // 你的公网 IP
//
//    if (connect(sockfd, (sockaddr*)&servAddr, sizeof(servAddr)) < 0)
//    {
//        perror("connect error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "[Client] 已连接服务器 39.101.75.151:10001" << endl;
//
//    // 3. 循环发送心跳包
//    while (true)
//    {
//        // 3.1 组装心跳包体
//        HEARTBEAT hb;
//        memset(&hb, 0, sizeof(hb));
//        strncpy(hb.account, accountStr.c_str(), sizeof(hb.account) - 1);
//
//        // 3.2 组装请求头
//        head h;              // 这里用的是你项目里的 head 类型
//        memset(&h, 0, sizeof(h));
//        h.type = 100;        // 心跳包类型
//        h.length = sizeof(HEARTBEAT);
//        // 目前我们对 type=100 没做 CRC 校验，这里 CRC 可以先不管，默认全 0
//
//        // 3.3 先发 head
//        ssize_t w1 = write(sockfd, &h, sizeof(h));
//        if (w1 <= 0)
//        {
//            perror("write head error");
//            break;
//        }
//
//        // 3.4 再发 body
//        ssize_t w2 = write(sockfd, &hb, sizeof(hb));
//        if (w2 <= 0)
//        {
//            perror("write body error");
//            break;
//        }
//
//        cout << "[Client] 已发送心跳: account = " << hb.account
//            << " （间隔 " << HEARTBEAT_INTERVAL << " 秒）" << endl;
//
//        // 3.5 等待一段时间再发下一次
//        sleep(HEARTBEAT_INTERVAL);
//    }
//
//    close(sockfd);
//    return 0;
//}


//#include <iostream>
//#include <string.h>
//#include <arpa/inet.h>
//#include <sys/socket.h>
//#include <unistd.h>
//
//#include "protocol.h"
//
//using namespace std;
//
//int main()
//{
//    // 固定账号
//    const char ACCOUNT[] = "18937995225";
//
//    // 1. 创建 socket
//    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
//    if (sockfd < 0)
//    {
//        perror("socket error");
//        return 1;
//    }
//
//    // 2. 连接到你的前置服务器（公网 IP + 10001 端口）
//    sockaddr_in servAddr;
//    memset(&servAddr, 0, sizeof(servAddr));
//    servAddr.sin_family = AF_INET;
//    servAddr.sin_port = htons(10001);
//    servAddr.sin_addr.s_addr = inet_addr("39.101.75.151");
//
//    if (connect(sockfd, (sockaddr*)&servAddr, sizeof(servAddr)) < 0)
//    {
//        perror("connect error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "[Client] 已连接服务器 39.101.75.151:10001" << endl;
//
//    // ================== 第一步：视频上传（元数据） ==================
//    VIDEOUPLOAD vu;
//    memset(&vu, 0, sizeof(vu));
//    strncpy(vu.account, ACCOUNT, sizeof(vu.account) - 1);
//    strncpy(vu.name, "test_video_001.mp4", sizeof(vu.name) - 1);
//    // 这里随便填一些路径，后端只当元数据用
//    strncpy(vu.path, "/client/path/test_video_001.mp4", sizeof(vu.path) - 1);
//    strncpy(vu.imagePath, "/client/path/test_video_001.jpg", sizeof(vu.imagePath) - 1);
//    vu.frame = 120;  // 假设总帧数 120
//    // 上传时间，给一个正常的 DATETIME 格式，方便 MySQL 接收
//    strncpy(vu.date, "2025-12-05 12:00:00", sizeof(vu.date) - 1);
//    strncpy(vu.location, "test location", sizeof(vu.location) - 1);
//    vu.mode = 1; // 1=行车
//
//    head h1;
//    memset(&h1, 0, sizeof(h1));
//    h1.type = 5;                 // 5-视频上传（非视频本体）
//    h1.length = sizeof(VIDEOUPLOAD);
//
//    // 先发 head
//    ssize_t w1 = write(sockfd, &h1, sizeof(h1));
//    if (w1 <= 0)
//    {
//        perror("write videoUpload head error");
//        close(sockfd);
//        return 1;
//    }
//
//    // 再发 body
//    ssize_t w2 = write(sockfd, &vu, sizeof(vu));
//    if (w2 <= 0)
//    {
//        perror("write videoUpload body error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "[Client] 已发送视频上传请求: name = " << vu.name
//        << ", account = " << vu.account << endl;
//
//    // 收视频上传返回：head + FEEDVIDEO
//    head respHead1;
//    memset(&respHead1, 0, sizeof(respHead1));
//    ssize_t r1 = read(sockfd, &respHead1, sizeof(respHead1));
//    if (r1 <= 0)
//    {
//        perror("read respHead1 error");
//        close(sockfd);
//        return 1;
//    }
//
//    if (respHead1.length != (int)sizeof(FEEDVIDEO))
//    {
//        cout << "[Client] 视频上传返回长度异常: " << respHead1.length << endl;
//        close(sockfd);
//        return 1;
//    }
//
//    FEEDVIDEO fv1;
//    memset(&fv1, 0, sizeof(fv1));
//    ssize_t r2 = read(sockfd, &fv1, sizeof(fv1));
//    if (r2 <= 0)
//    {
//        perror("read FEEDVIDEO1 error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "[Client] 视频上传结果: type = " << fv1.type
//        << ", msg = " << fv1.msg << endl;
//
//    // ================== 第二步：上传播放记录 ==================
//    PLAYBACKRECORD pr;
//    memset(&pr, 0, sizeof(pr));
//    strncpy(pr.name, vu.name, sizeof(pr.name) - 1);       // 和刚才上传的视频同名
//    pr.frame = 50;                                        // 假设看到了第 50 帧
//    strncpy(pr.account, ACCOUNT, sizeof(pr.account) - 1); // 同一个账号
//
//    head h2;
//    memset(&h2, 0, sizeof(h2));
//    h2.type = 7;                 // 7-播放记录上传
//    h2.length = sizeof(PLAYBACKRECORD);
//
//    ssize_t w3 = write(sockfd, &h2, sizeof(h2));
//    if (w3 <= 0)
//    {
//        perror("write playbackRecord head error");
//        close(sockfd);
//        return 1;
//    }
//
//    ssize_t w4 = write(sockfd, &pr, sizeof(pr));
//    if (w4 <= 0)
//    {
//        perror("write playbackRecord body error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "[Client] 已发送播放记录: name = " << pr.name
//        << ", frame = " << pr.frame
//        << ", account = " << pr.account << endl;
//
//    // 收播放记录返回：head + FEEDVIDEO
//    head respHead2;
//    memset(&respHead2, 0, sizeof(respHead2));
//    ssize_t r3 = read(sockfd, &respHead2, sizeof(respHead2));
//    if (r3 <= 0)
//    {
//        perror("read respHead2 error");
//        close(sockfd);
//        return 1;
//    }
//
//    if (respHead2.length != (int)sizeof(FEEDVIDEO))
//    {
//        cout << "[Client] 播放记录返回长度异常: " << respHead2.length << endl;
//        close(sockfd);
//        return 1;
//    }
//
//    FEEDVIDEO fv2;
//    memset(&fv2, 0, sizeof(fv2));
//    ssize_t r4 = read(sockfd, &fv2, sizeof(fv2));
//    if (r4 <= 0)
//    {
//        perror("read FEEDVIDEO2 error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "[Client] 播放记录上传结果: type = " << fv2.type
//        << ", msg = " << fv2.msg << endl;
//
//    // ================== 第三步：视频列表分页查询（page=1） ==================
//    VIDEOLIST vl;
//    memset(&vl, 0, sizeof(vl));
//    vl.page = 1;  // 第一页
//    strncpy(vl.account, ACCOUNT, sizeof(vl.account) - 1);
//
//    head h3;
//    memset(&h3, 0, sizeof(h3));
//    h3.type = 4;              // 4-视频列表查询
//    h3.length = sizeof(VIDEOLIST);
//
//    ssize_t w5 = write(sockfd, &h3, sizeof(h3));
//    if (w5 <= 0)
//    {
//        perror("write videoList head error");
//        close(sockfd);
//        return 1;
//    }
//
//    ssize_t w6 = write(sockfd, &vl, sizeof(vl));
//    if (w6 <= 0)
//    {
//        perror("write videoList body error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "[Client] 已发送视频列表查询: page = " << vl.page
//        << ", account = " << vl.account << endl;
//
//    // 收列表返回：head + FEEDLIST
//    head respHead3;
//    memset(&respHead3, 0, sizeof(respHead3));
//    ssize_t r5 = read(sockfd, &respHead3, sizeof(respHead3));
//    if (r5 <= 0)
//    {
//        perror("read respHead3 error");
//        close(sockfd);
//        return 1;
//    }
//
//    if (respHead3.length != (int)sizeof(FEEDLIST))
//    {
//        cout << "[Client] 视频列表返回长度异常: " << respHead3.length << endl;
//        close(sockfd);
//        return 1;
//    }
//
//    FEEDLIST fl;
//    memset(&fl, 0, sizeof(fl));
//    ssize_t r6 = read(sockfd, &fl, sizeof(fl));
//    if (r6 <= 0)
//    {
//        perror("read FEEDLIST error");
//        close(sockfd);
//        return 1;
//    }
//
//    cout << "================= 视频列表返回 =================" << endl;
//    cout << "当前页: " << fl.page << " / 总页数: " << fl.totalPage
//        << " 账号: " << fl.account << endl;
//    cout << "本页视频数量: " << fl.count << endl;
//
//    for (int i = 0; i < fl.count && i < 6; ++i)
//    {
//        cout << "第 " << (i + 1) << " 个:" << endl;
//        cout << "    名称: " << fl.video[i].name << endl;
//        cout << "    总帧数: " << fl.video[i].totalFrame << endl;
//        cout << "    已播放帧数: " << fl.video[i].playFrame << endl;
//        cout << "    路径: " << fl.video[i].path << endl;
//        cout << endl;
//    }
//    cout << "================= 结束 =================" << endl;
//
//    close(sockfd);
//    return 0;
//}
