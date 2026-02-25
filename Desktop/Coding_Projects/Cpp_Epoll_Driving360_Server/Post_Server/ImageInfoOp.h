#pragma once
#include "DBConnect.h"
#include "protocol.h"

// 处理 image_info 表相关的操作
class ImageInfoOp
{
public:
    // 构造函数，接收一个 DBConnect*
    ImageInfoOp(DBConnect* db);

    // 把 MERGESAVE 写入 image_info 表
    void insertImageInfo(const MERGESAVE& info);

    // 按账号分页查询图片列表（每页 6 条）
    bool queryImageList(const IMAGELIST& req, FEEDIMAGELIST& out);

private:
    DBConnect* m_db;  // 持有一份指针，不负责释放
};
