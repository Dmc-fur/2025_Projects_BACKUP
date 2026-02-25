#include "ImageInfoOp.h"
#include <string.h>
#include <iostream>
using namespace std;

ImageInfoOp::ImageInfoOp(DBConnect* db)
{
    m_db = db;
}

void ImageInfoOp::insertImageInfo(const MERGESAVE& info)
{
    if (m_db == NULL || !m_db->isConnected())
    {
        cout << "[ImageInfoOp] 数据库未连接，无法写入图片信息" << endl;
        return;
    }

    // "YYYY-MM-DD HH:MM:SS" 格式
    char sql[512];
    memset(sql, 0, sizeof(sql));

    // image_type 固定为 3（手动上传），宽高先填 NULL
    snprintf(sql,
        sizeof(sql),
        "INSERT INTO image_info "
        "(image_name, account, upload_time, server_path, client_path, image_type, image_width, image_height) "
        "VALUES ('%s', '%s', '%s', '%s', '%s', 3, NULL, NULL)",
        info.name,
        info.account,
        info.date,
        info.server_path,
        info.client_path );

    bool ok = m_db->execUpdate(sql);
    if (!ok)
    {
        cout << "[ImageInfoOp] 写入 image_info 失败，图片名 = " << info.name
            << " 上传账号 = " << info.account << endl;
    }
    else
    {
        cout << "[ImageInfoOp] 已写入 image_info 一条记录，图片名 = " << info.name
            << " 上传账号 = " << info.account << endl;
    }
}

bool ImageInfoOp::queryImageList(const IMAGELIST& req, FEEDIMAGELIST& out)
{
    if (this->m_db == NULL)
    {
        cout << "[ImageInfoOp] 数据库指针为空，无法查询图片列表" << endl;
        return false;
    }

    // 先把返回结构体清零
    memset(&out, 0, sizeof(out));

    // 填上账号，页码先按客户端请求来，后面会做修正
    out.page = req.page;
    strncpy(out.account, req.account, sizeof(out.account) - 1);

    const int PAGE_SIZE = 6;    // 每页 6 张图片

    // ============ 第一步：查询总数 =============
    char sql[512];
    memset(sql, 0, sizeof(sql));

    snprintf(sql,
        sizeof(sql),
        "SELECT COUNT(*) FROM image_info WHERE account = '%s'",
        req.account);

    MYSQL_RES* res = NULL;
    bool ok = this->m_db->execQuery(sql, res);
    if (!ok || res == NULL)
    {
        cout << "[ImageInfoOp] 查询图片总数失败，SQL = " << sql << endl;
        return false;
    }

    long long totalCount = 0;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row != NULL && row[0] != NULL)
    {
        totalCount = atoll(row[0]);
    }
    mysql_free_result(res);
    res = NULL;

    if (totalCount == 0)
    {
        // 这个账号目前没有任何图片记录
        out.totalPage = 0;
        out.count = 0;

        cout << "[ImageInfoOp] 用户 " << req.account << " 暂无图片记录" << endl;
        return true;
    }

    // ============ 计算总页数（向上取整） ============
    int totalPage = (int)(totalCount / PAGE_SIZE);
    long long remain = totalCount % PAGE_SIZE;
    if (remain > 0)
    {
        totalPage = totalPage + 1;
    }
    out.totalPage = totalPage;

    // 页码修正：客户端从 1 开始，如果传 0 或负数，改成 1；如果超过最大页，压到最大页
    int page = req.page;
    if (page < 1)
    {
        page = 1;
    }
    if (page > totalPage)
    {
        page = totalPage;
    }
    out.page = page;

    int offset = (page - 1) * PAGE_SIZE;

    // ============ 第二步：查出本页的图片列表 ============
    memset(sql, 0, sizeof(sql));
    snprintf(sql,
        sizeof(sql),
        "SELECT image_name, client_path "   // 使用client_path回复前端
        "FROM image_info "
        "WHERE account = '%s' "
        "ORDER BY upload_time DESC, image_id DESC "
        "LIMIT %d,%d",
        req.account,
        offset,
        PAGE_SIZE);

    ok = this->m_db->execQuery(sql, res);
    if (!ok || res == NULL)
    {
        cout << "[ImageInfoOp] 查询图片列表失败，SQL = " << sql << endl;
        return false;
    }

    int index = 0;
    while (true)
    {
        row = mysql_fetch_row(res);
        if (row == NULL)
        {
            break;
        }
        if (index >= PAGE_SIZE)
        {
            break;
        }

        IMAGE img;
        memset(&img, 0, sizeof(img));

        // image_name
        if (row[0] != NULL)
        {
            strncpy(img.name, row[0], sizeof(img.name) - 1);
        }

        // 用 client_path 回给前端
        if (row[1] != NULL)
        {
            strncpy(img.path, row[1], sizeof(img.path) - 1);
        }

        out.image[index] = img;
        index = index + 1;
    }

    out.count = index;

    mysql_free_result(res);
    res = NULL;

    cout << "[ImageInfoOp] 图片列表查询完成，account = " << req.account
        << "，page = " << out.page << "/" << out.totalPage
        << "，本页数量 = " << out.count << endl;

    return true;
}