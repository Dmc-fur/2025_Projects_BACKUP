#pragma once

#include <mysql/mysql.h>
#include <string.h>
#include <iostream>
using namespace std;

#include "DBConnect.h"
#include "protocol.h"

// 专门负责 video_info / video_play_record 表的操作
class VideoInfoOp
{
public:
    // 构造函数，和 UserInfoOp 一样，使用外部已经连接好的 DBConnect
    VideoInfoOp(DBConnect* db);

    // 5-视频上传：保存视频基础信息（元数据）
    void saveVideoUpload(const VIDEOUPLOAD& req, FEEDVIDEO& resp);

    // 7-播放记录上传：保存 / 更新播放记录
    void savePlayRecord(const PLAYBACKRECORD& req, FEEDVIDEO& resp);

    // 4-视频列表分页查询：返回 FEEDLIST
    void queryVideoList(const VIDEOLIST& req, FEEDLIST& resp);

private:
    DBConnect* m_db;

    // 根据视频名称查 video_id（简单按名字匹配，取第一条）
    int getVideoIdByName(const char* name);
};
