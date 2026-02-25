#include "ImageSaveSender.h"

ImageSaveSender::ImageSaveSender()
{
    msgid = -1;
    inited = false;
}

ImageSaveSender::~ImageSaveSender()
{
    // 不在这里删队列，避免把后置用的队列也删掉
}

ImageSaveSender& ImageSaveSender::instance()
{
    static ImageSaveSender inst;
    return inst;
}

bool ImageSaveSender::init()
{
    if (inited)
    {
        return true;
    }

    // 和后置约定好：用 /tmp + 0x45 作为 key
    key_t key = ftok("/tmp", 0x45);
    if (key == -1)
    {
        cout << "[ImageSaveSender] ftok 失败" << endl;
        return false;
    }

    // 如果队列不存在就创建，权限 0666
    msgid = msgget(key, IPC_CREAT | 0666);
    if (msgid == -1)
    {
        cout << "[ImageSaveSender] msgget 失败" << endl;
        return false;
    }

    inited = true;
    cout << "[ImageSaveSender] 消息队列初始化成功, msgid = " << msgid << endl;
    return true;
}

bool ImageSaveSender::send(const MERGESAVE& meta)
{
    if (!inited)
    {
        if (!init())
        {
            return false;
        }
    }

    // 拷贝一份，避免直接改调用方传进来的 meta
    MERGESAVE msg;
    memset(&msg, 0, sizeof(msg));
    msg = meta;

    if (msg.mtype == 0)
    {
        // 统一用 1，当普通消息处理
        msg.mtype = 1;
    }

    // System V 规定：长度参数不包含 mtype 那个 long
    int ret = msgsnd(msgid, &msg, sizeof(MERGESAVE) - sizeof(long), 0);
    if (ret == -1)
    {
        cout << "[ImageSaveSender] msgsnd 发送失败" << endl;
        return false;
    }

    cout << "[ImageSaveSender] 已发送图片入库消息, name = " << msg.name
        << " account = " << msg.account << endl;

    return true;
}
