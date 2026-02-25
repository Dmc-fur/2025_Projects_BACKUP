#pragma once
#include "protocol.h"

// 共享内存里交换的数据，一次只放一个完整包
struct ShmPacket
{
    int  usedFlag;   // 0: 空闲  1: 有效数据
    int  clientfd;   // 前置服务器回包时要用
    head h;          // 协议头
    char body[1500]; // 协议体原始字节，真实长度由 h.length 决定
};
