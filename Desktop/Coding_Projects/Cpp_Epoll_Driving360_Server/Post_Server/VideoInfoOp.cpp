#include "VideoInfoOp.h"
using namespace std;

VideoInfoOp::VideoInfoOp(DBConnect* db)
{
    this->m_db = db;
}

// 内部小工具：根据视频名称查 video_id
int VideoInfoOp::getVideoIdByName(const char* name)
{
    char sql[512];
    memset(sql, 0, sizeof(sql));

    // 这里只按 video_name 查，取第一条
    snprintf(sql,
        sizeof(sql),
        "SELECT video_id FROM video_info "
        "WHERE video_name = '%s' "
        "LIMIT 1",
        name);

    MYSQL_RES* res = NULL;
    bool ok = this->m_db->execQuery(sql, res);
    if (!ok || res == NULL)
    {
        cout << "[VideoInfoOp] 查询 video_id 失败" << endl;
        if (res != NULL)
        {
            mysql_free_result(res);
        }
        return -1;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    if (row == NULL || row[0] == NULL)
    {
        mysql_free_result(res);
        return -1;
    }

    int videoId = atoi(row[0]);

    mysql_free_result(res);

    return videoId;
}

// ================== 5-视频上传信息入库 ==================
void VideoInfoOp::saveVideoUpload(const VIDEOUPLOAD& req, FEEDVIDEO& resp)
{
    memset(&resp, 0, sizeof(resp));

    // 只负责写 video_info 表
    char sql[1024];
    memset(sql, 0, sizeof(sql));

    snprintf(sql,
        sizeof(sql),
        "INSERT INTO video_info "
        "(video_name, account, upload_time, storage_path, total_frame, video_mode, image_path, location) "
        "VALUES ('%s', '%s', '%s', '%s', %d, %d, '%s', '%s')",
        req.name,
        req.account,
        req.date,
        req.path,       // 视频在客户端上的保存路径
        req.frame,
        req.mode,
        req.imagePath,  // 封面图片路径
        req.location);

    bool ok = this->m_db->execUpdate(sql);
    if (!ok)
    {
        cout << "[VideoInfoOp] 视频信息入库失败: sql = " << sql << endl;
        resp.type = 2; // 约定：2 表示失败
        strncpy(resp.msg, "视频信息入库失败", sizeof(resp.msg) - 1);
        return;
    }

    cout << "[VideoInfoOp] 视频信息入库成功: name = " << req.name
        << " account = " << req.account << endl;

    resp.type = 1; // 约定：1 表示成功
    strncpy(resp.msg, "视频信息入库成功", sizeof(resp.msg) - 1);
}

// ================== 7-播放记录上传 ==================
void VideoInfoOp::savePlayRecord(const PLAYBACKRECORD& req, FEEDVIDEO& resp)
{
    memset(&resp, 0, sizeof(resp));

    // 先根据视频名称查一把 video_id
    int videoId = getVideoIdByName(req.name);
    if (videoId <= 0)
    {
        cout << "[VideoInfoOp] 找不到对应的视频，无法写播放记录: name = "
            << req.name << endl;
        resp.type = 2;
        strncpy(resp.msg, "找不到对应的视频", sizeof(resp.msg) - 1);
        return;
    }

    char sql[512];
    memset(sql, 0, sizeof(sql));

    // 先看看是否已经有这个视频 + 这个账号的播放记录
    snprintf(sql,
        sizeof(sql),
        "SELECT record_id FROM video_play_record "
        "WHERE video_id = %d AND account = '%s' "
        "ORDER BY record_id DESC "
        "LIMIT 1",
        videoId,
        req.account);

    MYSQL_RES* res = NULL;
    bool ok = this->m_db->execQuery(sql, res);
    if (!ok)
    {
        cout << "[VideoInfoOp] 查询播放记录失败" << endl;
        if (res != NULL)
        {
            mysql_free_result(res);
        }

        resp.type = 2;
        strncpy(resp.msg, "播放记录更新失败", sizeof(resp.msg) - 1);
        return;
    }

    int recordId = -1;
    if (res != NULL)
    {
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row != NULL && row[0] != NULL)
        {
            recordId = atoi(row[0]);
        }
        mysql_free_result(res);
    }

    memset(sql, 0, sizeof(sql));

    if (recordId > 0)
    {
        // 已经有记录，就做更新
        snprintf(sql,
            sizeof(sql),
            "UPDATE video_play_record "
            "SET last_play_frame = %d, last_play_time = NOW() "
            "WHERE record_id = %d",
            req.frame,
            recordId);
    }
    else
    {
        // 没有记录，新插一条
        snprintf(sql,
            sizeof(sql),
            "INSERT INTO video_play_record "
            "(video_id, account, last_play_frame, last_play_time) "
            "VALUES (%d, '%s', %d, NOW())",
            videoId,
            req.account,
            req.frame);
    }

    ok = this->m_db->execUpdate(sql);
    if (!ok)
    {
        cout << "[VideoInfoOp] 播放记录写入失败: sql = " << sql << endl;
        resp.type = 2;
        strncpy(resp.msg, "播放记录更新失败", sizeof(resp.msg) - 1);
        return;
    }

    cout << "[VideoInfoOp] 播放记录写入成功: videoId = " << videoId
        << " account = " << req.account
        << " frame = " << req.frame << endl;

    resp.type = 1;
    strncpy(resp.msg, "播放记录更新成功", sizeof(resp.msg) - 1);
}


// ================== 4-视频列表分页查询 ==================
void VideoInfoOp::queryVideoList(const VIDEOLIST& req, FEEDLIST& resp)
{
    memset(&resp, 0, sizeof(resp));
    resp.page = req.page;
    strncpy(resp.account, req.account, sizeof(resp.account) - 1);

    int pageSize = 6;
    int page = req.page;
    if (page <= 0)
    {
        page = 1;
    }

    // 1）先查总数量，得到总页数
    char sql[512];
    memset(sql, 0, sizeof(sql));

    snprintf(sql,
        sizeof(sql),
        "SELECT COUNT(*) FROM video_info");

    MYSQL_RES* res = NULL;
    bool ok = this->m_db->execQuery(sql, res);
    if (!ok || res == NULL)
    {
        cout << "[VideoInfoOp] 查询视频总数量失败" << endl;
        if (res != NULL)
        {
            mysql_free_result(res);
        }
        resp.totalPage = 0;
        resp.count = 0;
        return;
    }

    int totalCount = 0;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row != NULL && row[0] != NULL)
    {
        totalCount = atoi(row[0]);
    }
    mysql_free_result(res);

    if (totalCount == 0)
    {
        resp.totalPage = 0;
        resp.count = 0;
        return;
    }

    int totalPage = totalCount / pageSize;
    if (totalCount % pageSize != 0)
    {
        totalPage = totalPage + 1;
    }
    resp.totalPage = totalPage;

    if (page > totalPage)
    {
        page = totalPage;
    }
    resp.page = page;

    int offset = (page - 1) * pageSize;

    // 2）查当前页的视频列表，并带出“当前观看用户”的播放进度
    memset(sql, 0, sizeof(sql));
    snprintf(sql,
        sizeof(sql),
        "SELECT v.video_name, v.total_frame, "
        "IFNULL(r.last_play_frame, 0) AS last_play_frame, "
        "v.storage_path, v.image_path "
        "FROM video_info v "
        "LEFT JOIN video_play_record r "
        "ON v.video_id = r.video_id AND r.account = '%s' "
        "ORDER BY v.upload_time DESC "
        "LIMIT %d OFFSET %d",
        req.account,
        pageSize,
        offset);

    res = NULL;
    ok = this->m_db->execQuery(sql, res);
    if (!ok || res == NULL)
    {
        cout << "[VideoInfoOp] 查询视频列表失败" << endl;
        if (res != NULL)
        {
            mysql_free_result(res);
        }
        resp.count = 0;
        return;
    }

    int index = 0;
    while (true)
    {
        row = mysql_fetch_row(res);// 从查询结果里一行一行取数据
        // 返回当前行，row[i] 就是第 i 列（从 0 开始），类型都是 char*
        // row[i] 不是对应“某一张表”的第 i 列，而是对应 SELECT 语句里第 i 个“选出来的东西”

        if (row == NULL || index >= 6){
            break;
        }

        VIDEO& v = resp.video[index];
        memset(&v, 0, sizeof(v));

        if (row[0] != NULL){
            strncpy(v.name, row[0], sizeof(v.name) - 1);
        }

        if (row[1] != NULL){
            v.totalFrame = atoi(row[1]);
        }
        else{
            v.totalFrame = 0;
        }

        if (row[2] != NULL){
            v.playFrame = atoi(row[2]);
        }
        else{
            v.playFrame = 0;
        }

        if (row[3] != NULL){
            strncpy(v.path, row[3], sizeof(v.path) - 1);
        }

        if (row[4] != NULL) {
            strncpy(v.imagePath, row[4], sizeof(v.imagePath) - 1);
        }

        index = index + 1;
    }

    mysql_free_result(res);

    resp.count = index;
}