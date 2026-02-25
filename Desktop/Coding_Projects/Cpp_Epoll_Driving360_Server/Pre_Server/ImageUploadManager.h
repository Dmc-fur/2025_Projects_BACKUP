#pragma once
#include "protocol.h"
#include <map>
#include <string>
#include <vector>
#include <string.h>

// 这个结构表示“某一个完整图片文件（按用户名 + 文件名区分）”的在内存中的收包状态
struct ImageFileInfo
{
    char account[20];   // 上传者账号
    char name[30];      // 图片文件名

    // 分片相关信息
    int totalNum;       // 原文件总分片数
    int totalLen;       // 原文件总字节数
    int receivedBytes;  // 当前已经收到的字节数（调试统计用）

    // 分片内容：key = 分片序号 index，value = 该分片的二进制内容
    std::map<int, std::string> chunks;

    // 记录客户端本地路径（来自 FILEEND.path）
    char clientPath[50];

    // 标记客户端是否已经发过“文件发送完成确认”
    bool finishedFlag;

    ImageFileInfo()
    {
        memset(account, 0, sizeof(account));
        memset(name, 0, sizeof(name));
        totalNum = 0;
        totalLen = 0;
        receivedBytes = 0;
        memset(clientPath, 0, sizeof(clientPath));
        finishedFlag = false;
    }
};

// 单例管理器：负责管理所有正在上传的图片
class ImageUploadManager
{
public:
    // 获取单例
    static ImageUploadManager& instance();

    // 收到一片图片分片时调用
    void addChunk(const IMAGEUPLOAD& pkg);

    // 收到文件发送完成确认时调用
    //  - missingIndexList：输出缺失的分片序号列表（如果有缺）
    //  - serverPath：如果所有分片齐全并成功写盘，这里返回服务器上的保存路径
    // 返回值：
    //  - true  = 分片齐全且写盘成功
    //  - false = 有缺片 或 写盘失败（具体看 missingIndexList 是否为空）
    bool onFileEnd(const FILEEND& fe,
        std::vector<int>& missingIndexList,
        std::string& serverPath);

private:
    ImageUploadManager();
    ~ImageUploadManager();

    // 根据 account + name 生成 map 的 key
    std::string makeKey(const char* account, const char* name);

    // 确保保存图片的目录存在（第一次用会 mkdir）
    void ensureSaveDirExists();

    // 按 index 从 0..totalNum-1 顺序把所有分片写入一个文件
    bool mergeAndSave(ImageFileInfo& info, const std::string& serverPath);

private:
    // key: "account|name"
    std::map<std::string, ImageFileInfo> m_files;
};
