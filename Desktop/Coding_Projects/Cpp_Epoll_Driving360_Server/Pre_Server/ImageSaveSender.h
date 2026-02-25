#pragma once

#include <sys/ipc.h>
#include <sys/msg.h>
#include <iostream>
#include <cstring>
#include "protocol.h"

using namespace std;

// 用来把 MERGESAVE 丢进消息队列，交给后置服务器去写 MySQL
class ImageSaveSender
{
public:
    // 单例调用：ImageSaveSender::instance().send(meta);
    static ImageSaveSender& instance();

    // 发送一条图片入库消息
    bool send(const MERGESAVE& meta);

private:
    ImageSaveSender();
    ~ImageSaveSender();

    bool init();    // 内部初始化消息队列

private:
    int  msgid;     // 消息队列 id
    bool inited;    // 是否已经初始化过
};
