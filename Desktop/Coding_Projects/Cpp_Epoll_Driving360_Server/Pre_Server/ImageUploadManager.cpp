#include "ImageUploadManager.h"
#include <iostream>
#include <fstream>
#include <sys/stat.h>
#include <sys/types.h>

using namespace std;

// 图片在服务器上的统一保存目录（相对于前置服务器可执行文件的工作目录）
static const std::string IMAGE_SAVE_DIR = "./images/";

// 单例实现
ImageUploadManager& ImageUploadManager::instance()
{
    static ImageUploadManager inst;
    return inst;
}

ImageUploadManager::ImageUploadManager()
{
}

ImageUploadManager::~ImageUploadManager()
{
}

std::string ImageUploadManager::makeKey(const char* account, const char* name)
{
    // 用 “账号|文件名” 来做唯一键，避免不同用户重名图片冲突
    std::string key(account);
    key += "|";
    key += name;
    return key;
}

void ImageUploadManager::ensureSaveDirExists()
{
    struct stat st;
    // 如果目录不存在，就创建
    if (stat(IMAGE_SAVE_DIR.c_str(), &st) != 0)
    {
        // 0777 权限你可以按需调整
        if (mkdir(IMAGE_SAVE_DIR.c_str(), 0777) != 0)
        {
            perror("[ImageUploadManager] mkdir IMAGE_SAVE_DIR failed");
        }
    }
    else
    {
        // 已经存在且不是目录，理论上不该出现，这里只做一个提示
        if (!S_ISDIR(st.st_mode))
        {
            cerr << "[ImageUploadManager] WARNING: "
                << IMAGE_SAVE_DIR << " exists but is not a directory." << endl;
        }
    }
}

void ImageUploadManager::addChunk(const IMAGEUPLOAD& pkg)
{
    // 1. 找到对应文件的 ImageFileInfo（不存在则创建）
    std::string key = makeKey(pkg.account, pkg.name);
    ImageFileInfo& info = m_files[key];  // 如果 key 不存在，会默认构造一个

    // 2. 如果是第一次收到这个文件的分片，把一些基础信息填进去
    if (info.totalNum == 0)
    {
        // 第一次收到，初始化基础信息
        strncpy(info.account, pkg.account, sizeof(info.account) - 1);
        strncpy(info.name, pkg.name, sizeof(info.name) - 1);
        info.totalNum = pkg.totalNum;
        info.totalLen = pkg.totalLen;
    }

    // 3. 把当前分片的数据保存到 map<index, string> 里
    //    注意：这里使用 currentLen 来截取有效字节数
    std::string dataChunk(pkg.data, pkg.currentLen);
    info.chunks[pkg.index] = dataChunk;

    info.receivedBytes += pkg.currentLen;

    cout << "[ImageUploadManager] 收到图片分片: "
        << "name=" << info.name
        << " account=" << info.account
        << " index=" << pkg.index << "/" << (info.totalNum - 1)
        << " currentLen=" << pkg.currentLen
        << " receivedBytes=" << info.receivedBytes
        << "/" << info.totalLen
        << endl;
}

bool ImageUploadManager::mergeAndSave(ImageFileInfo& info, const std::string& serverPath)
{
    ensureSaveDirExists();

    ofstream ofs(serverPath.c_str(), ios::binary);
    if (!ofs.is_open())
    {
        cerr << "[ImageUploadManager] 打开文件失败，路径 = " << serverPath << endl;
        return false;
    }

    // 按 index 从 0 到 totalNum-1 顺序写入
    for (int i = 0; i < info.totalNum; ++i)
    {
        auto it = info.chunks.find(i);
        if (it == info.chunks.end())
        {
            cerr << "[ImageUploadManager] mergeAndSave 过程中发现缺失分片 index = " << i << endl;
            ofs.close();
            return false;
        }

        const std::string& chunk = it->second;
        ofs.write(chunk.data(), chunk.size());
    }

    ofs.close();

    cout << "[ImageUploadManager] 图片已成功写盘，路径 = " << serverPath << endl;
    return true;
}

bool ImageUploadManager::onFileEnd(const FILEEND& fe,
    std::vector<int>& missingIndexList,
    std::string& serverPath)
{
    std::string key = makeKey(fe.username, fe.filename);
    auto it = m_files.find(key);
    if (it == m_files.end())
    {
        cerr << "[ImageUploadManager] onFileEnd: 找不到对应的文件信息，"
            << "username=" << fe.username
            << " filename=" << fe.filename << endl;
        return false;
    }

    ImageFileInfo& info = it->second;
    info.finishedFlag = true;
    strncpy(info.clientPath, fe.path, sizeof(info.clientPath) - 1);

    cout << "[ImageUploadManager] 收到文件发送完成确认: "
        << "username=" << fe.username
        << " filename=" << fe.filename
        << " flag=" << fe.flag
        << " clientPath=" << info.clientPath
        << endl;

    // 1. 遍历 0..totalNum-1，查找缺失的分片 index
    missingIndexList.clear();
    for (int i = 0; i < info.totalNum; ++i)
    {
        if (info.chunks.find(i) == info.chunks.end())
        {
            missingIndexList.push_back(i);
        }
    }

    if (!missingIndexList.empty())
    {
        // 有缺失分片，不进行写盘，返回 false，并把缺失列表交给调用方处理（发重传请求）
        cout << "[ImageUploadManager] 当前文件分片不完整，缺失分片数量 = "
            << missingIndexList.size() << endl;
        return false;
    }

    // 2. 没有缺失分片，执行写盘
    //    这里给服务器文件起一个简单的名字：account_filename
    std::string safeName(info.name);
    std::string safeAccount(info.account);
    serverPath = IMAGE_SAVE_DIR + safeAccount + "_" + safeName;

    bool ok = mergeAndSave(info, serverPath);
    if (!ok)
    {
        cerr << "[ImageUploadManager] mergeAndSave 失败" << endl;
        return false;
    }

    // 3. 写盘成功后，如果不再需要分片内容，可以清理内存，或者直接 erase 掉整条记录
    //    这里演示一下直接清理分片，保留基本信息（方便后续扩展，比如调试）。
    info.chunks.clear();

    cout << "[ImageUploadManager] 文件分片齐全且写盘成功，"
        << "serverPath=" << serverPath << endl;

    return true;
}
