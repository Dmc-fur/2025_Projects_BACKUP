// Post_Server / main.cpp

#include "PreToPostMemory.h"
#include "PostToPreMemory.h"
#include "ShmPacket.h"
#include "protocol.h"

#include "DBConnect.h"
#include "UserInfoOp.h"
#include "ImageInfoOp.h"
#include "VideoInfoOp.h"
#include "OperationLogOp.h"

#include <sys/ipc.h>
#include <sys/msg.h>
#include <iostream>
#include <string.h>
#include <unistd.h>

using namespace std;

int main()
{
    // 1. 初始化共享内存（前置 <-> 后置）
    PreToPostMemory preToPost;
    PostToPreMemory postToPre;

    if (!preToPost.init() || !postToPre.init())
    {
        cout << "[Post_Server] 共享内存初始化失败" << endl;
        return 0;
    }

    ShmPacket* reqPkt = preToPost.getPacket();
    ShmPacket* resPkt = postToPre.getPacket();

    // 2. 连接数据库
    DBConnect db;
    bool dbOk = db.connectDB("127.0.0.1", "root", "Password_123", "dmc_car_assist", 3306);

    if (!dbOk)
    {
        cout << "[Post_Server] 无法连接数据库，程序退出" << endl;
        return 0;
    }

    

    UserInfoOp userOp(&db); // 登录 / 注册业务用的操作类
    ImageInfoOp imgOp(&db); // 图片信息用的操作类
    VideoInfoOp videoOp(&db); // 视频相关的入库 / 查询操作类
    OperationLogOp logOp(&db); // 日志操作类


    // 3. 初始化图片入库用的消息队列（前置发 MERGESAVE，后置在这里收）
    key_t imgKey = ftok("/tmp", 0x45);
    int imgMsgId = -1;

    if (imgKey == -1)
    {
        cout << "[Post_Server] ftok /tmp 0x45 失败，图片消息队列不可用" << endl;
    }
    else
    {
        imgMsgId = msgget(imgKey, IPC_CREAT | 0666);
        if (imgMsgId == -1)
        {
            cout << "[Post_Server] msgget 图片消息队列失败" << endl;
        }
        else
        {
            cout << "[Post_Server] 图片消息队列初始化成功, id = " << imgMsgId << endl;
        }
    }

    cout << "===== 后置服务器启动，等待前置服务器请求 =====" << endl;

    while (true)
    {
        // ================== 先处理“图片入库”的消息队列 ==================
        if (imgMsgId != -1)
        {
            while (true)
            {
                MERGESAVE msg;
                memset(&msg, 0, sizeof(msg));

                // IPC_NOWAIT：没有消息时立刻返回，不阻塞下面的共享内存逻辑
                ssize_t n = msgrcv(imgMsgId,
                    &msg,
                    sizeof(MERGESAVE) - sizeof(long),
                    0,
                    IPC_NOWAIT);
                if (n <= 0)
                {
                    // 队列暂时没消息，跳出内层 while
                    break;
                }

                cout << "[Post_Server] 收到图片入库请求, name = " << msg.name
                    << " account = " << msg.account
                    << " server_path = " << msg.server_path
                    << " client_path = " << msg.client_path << endl;

                // 写入 image_info 表
                imgOp.insertImageInfo(msg);

                // 写日志：上传特征图片（operation_type = 4）
                {
                    string desc = "上传特征图片: ";
                    desc += msg.name;
                    // 默认插入成功，result = 1
                    logOp.writeLog(msg.account, 4, desc, 1);
                }
            }
        }

        // 检查一下是否到导出时间（内部自己判断 5 分钟）
        logOp.tryExportLogs();

        // ================== 处理“前置 -> 后置”的共享内存请求 ==================
        if (reqPkt->usedFlag == 0)
        {
            // 没有新请求，就稍微睡一下，避免死循环占 CPU
            usleep(1000);
            continue;
        }

        // 拷贝一份请求内容出来，立刻把槽位标记为空
        ShmPacket req;
        memset(&req, 0, sizeof(req));
        req = *reqPkt;
        reqPkt->usedFlag = 0;

        // 方向提示：前置 -> 后置
        cout << "[前->后] clientfd = " << req.clientfd
            << "\t数据内容: type = " << req.h.type
            << ", length = " << req.h.length << endl;

        ShmPacket resp;
        memset(&resp, 0, sizeof(resp));
        resp.clientfd = req.clientfd;

        if (req.h.type == 1)
        {
            // 登录业务
            login lg;
            memset(&lg, 0, sizeof(lg));
            memcpy(&lg, req.body, sizeof(login));

            cout << "[Post_Server][登录] account = " << lg.account
                << " pwd = " << lg.pwd << endl;

            RESUSER body;
            memset(&body, 0, sizeof(body));

            // 调用数据库操作类做真实登录校验
            userOp.checkLogin(lg, body);

            resp.h.type = 1;                // 登录返回
            resp.h.length = sizeof(RESUSER);
            memcpy(resp.body, &body, sizeof(RESUSER));

            // ===== 登录日志 =====
            // RESUSER.type：3 = 成功，其它（1/4）视为失败
            if (body.type == 3)
            {
                // 只记录成功，避免账号不存在导致外键插入失败
                logOp.writeLog(lg.account, 1, "登录成功", 1);
            }

        }
        else if (req.h.type == 2)
        {
            // 注册业务
            regist rg;
            memset(&rg, 0, sizeof(rg));
            memcpy(&rg, req.body, sizeof(regist));

            cout << "[Post_Server][注册] account = " << rg.account
                << " pwd = " << rg.pwd
                << " nickname = " << rg.nickname << endl;

            RESUSER body;
            memset(&body, 0, sizeof(body));

            userOp.doRegister(rg, body);

            resp.h.type = 2;                // 注册返回
            resp.h.length = sizeof(RESUSER);
            memcpy(resp.body, &body, sizeof(RESUSER));

            // ===== 注册日志 =====
            // 比起登录那边的插入日志：这里注册成功时 user_info 已经插入，写日志不会触发外键错误
            if (body.type == 3)
            {
                logOp.writeLog(rg.account, 2, "注册成功", 1);
            }
        }
        else if (req.h.type == 10)
        {
            // ======================= 图片列表分页查询 =======================
            IMAGELIST q;
            memset(&q, 0, sizeof(q));
            memcpy(&q, req.body, sizeof(IMAGELIST));

            cout << "[Post_Server][图片列表查询] account = " << q.account
                << " page = " << q.page << endl;

            FEEDIMAGELIST body;
            memset(&body, 0, sizeof(body));

            bool ok = imgOp.queryImageList(q, body);
            if (!ok)
            {
                // 查询失败时，简单返回 count = 0，totalPage = 0
                body.page = q.page;
                strncpy(body.account, q.account, sizeof(body.account) - 1);
                body.totalPage = 0;
                body.count = 0;

                cout << "[Post_Server][图片列表查询] 查询失败，返回空列表" << endl;
            }

            resp.h.type = 10;
            resp.h.length = sizeof(FEEDIMAGELIST);
            memcpy(resp.body, &body, sizeof(FEEDIMAGELIST));

            // ===== 图片列表查询日志（operation_type = 6）=====

            if (ok){
                logOp.writeLog(q.account, 6, "图片列表查询成功", 1);
            }
            else{
                logOp.writeLog(q.account, 6, "图片列表查询失败", 0);
            }
        }
        else if (req.h.type == 5)
        {
            // ================= 5-视频上传信息 =================
            VIDEOUPLOAD vu;
            memset(&vu, 0, sizeof(vu));
            memcpy(&vu, req.body, sizeof(VIDEOUPLOAD));

            cout << "[Post_Server][视频上传] account = " << vu.account
                << " name = " << vu.name << endl;

            FEEDVIDEO body;
            memset(&body, 0, sizeof(body));

            videoOp.saveVideoUpload(vu, body);

            resp.h.type = 5;                 // 视频上传返回
            resp.h.length = sizeof(FEEDVIDEO);
            memcpy(resp.body, &body, sizeof(FEEDVIDEO));

            // ===== 视频上传日志（operation_type = 3）=====
            {
                int result = 0;
                string desc;

                if (body.type == 1)
                {
                    result = 1;
                    desc = "上传视频成功: ";
                    desc += vu.name;
                }
                else
                {
                    result = 0;
                    desc = "上传视频失败: ";
                    desc += vu.name;
                    desc += " - ";
                    desc += body.msg;  // 比如“数据库异常”
                }

                logOp.writeLog(vu.account, 3, desc, result);
            }
        }
        else if (req.h.type == 7)
        {
            // ================= 7-播放记录上传 =================
            PLAYBACKRECORD pr;
            memset(&pr, 0, sizeof(pr));
            memcpy(&pr, req.body, sizeof(PLAYBACKRECORD));

            cout << "[Post_Server][播放记录] account = " << pr.account
                << " name = " << pr.name
                << " frame = " << pr.frame << endl;

            FEEDVIDEO body;
            memset(&body, 0, sizeof(body));

            videoOp.savePlayRecord(pr, body);

            resp.h.type = 7;                 // 播放记录返回
            resp.h.length = sizeof(FEEDVIDEO);
            memcpy(resp.body, &body, sizeof(FEEDVIDEO));

            // ===== 播放记录日志（operation_type = 7，视为“播放视频”）=====
            {
                int result = 0;
                string desc;

                if (body.type == 1)
                {
                    result = 1;
                    desc = "更新播放记录成功: ";
                    desc += pr.name;
                }
                else
                {
                    result = 0;
                    desc = "更新播放记录失败: ";
                    desc += pr.name;
                    desc += " - ";
                    desc += body.msg;
                }

                logOp.writeLog(pr.account, 7, desc, result);

            }
        }
        else if (req.h.type == 4)
        {
            // ================= 4-视频列表分页查询 =================
            VIDEOLIST vl;
            memset(&vl, 0, sizeof(vl));
            memcpy(&vl, req.body, sizeof(VIDEOLIST));

            cout << "[Post_Server][视频列表查询] page = " << vl.page
                << " account = " << vl.account << endl;

            FEEDLIST body;
            memset(&body, 0, sizeof(body));

            videoOp.queryVideoList(vl, body);

            resp.h.type = 4;                 // 视频列表返回
            resp.h.length = sizeof(FEEDLIST);
            memcpy(resp.body, &body, sizeof(FEEDLIST));

            {
                // ===== 视频列表查询日志（operation_type = 5）=====
                int result = 1;  // 默认认为查询成功
                string desc = "视频列表查询: page = ";
                desc += to_string(body.page);
                desc += " count = ";
                desc += to_string(body.count);

                logOp.writeLog(vl.account, 5, desc, result);
            }
        }
        else
        {
            cout << "[Post_Server] 暂不处理的 type = " << req.h.type << "不写入日志表。" << endl;
            continue;
        }

        // 4. 等响应槽空出来，再写回给前置
        while (resPkt->usedFlag == 1)
        {
            usleep(1000);
        }

        *resPkt = resp;
        resPkt->usedFlag = 1;
    }

    return 0;
}
