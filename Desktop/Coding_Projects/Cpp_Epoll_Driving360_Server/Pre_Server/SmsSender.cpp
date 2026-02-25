#include "SmsSender.h"
#include <iostream>
#include <string>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <errno.h>
#include <stdlib.h>

using namespace std;

// 互亿无线服务器地址和接口路径
static const char* IHUYI_HOST = "106.ihuyi.cn";
static const char* IHUYI_PATH = "/webservice/sms.php?method=Submit&format=json";

static const char* IHUYI_ACCOUNT = "C92400241";                         // APIID
static const char* IHUYI_PASSWORD = "9a69c7f886e058ab21a8d96072906a9d";  // APIKEY

// 简单的 URL 编码，把非字母数字等字符转换为 %XX
static string urlEncode(const string& s)
{
    string out;
    char buf[4];

    for (size_t i = 0; i < s.size(); i++)
    {
        unsigned char c = (unsigned char)s[i];

        // 字母、数字、_ - . 这几个保留
        if ((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '_' || c == '-' || c == '.')
        {
            out.push_back((char)c);
        }
        else
        {
            snprintf(buf, sizeof(buf), "%%%02X", c);
            out.append(buf);
        }
    }

    return out;
}

// 建立到互亿无线服务器的 TCP 连接
static int connectToIhuyi()
{
    struct hostent* host = gethostbyname(IHUYI_HOST);
    if (host == NULL)
    {
        cout << "[SmsSender] gethostbyname 失败，host=" << IHUYI_HOST << endl;
        return -1;
    }

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        cout << "[SmsSender] socket 失败: " << strerror(errno) << endl;
        return -1;
    }

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    addr.sin_addr = *(struct in_addr*)host->h_addr;

    if (connect(sockfd, (sockaddr*)&addr, sizeof(addr)) < 0)
    {
        cout << "[SmsSender] connect 失败: " << strerror(errno) << endl;
        close(sockfd);
        return -1;
    }

    return sockfd;
}

// 把缓冲区全部写完
static bool writeAll(int fd, const char* buf, size_t len)
{
    size_t total = 0;
    while (total < len)
    {
        ssize_t n = write(fd, buf + total, len - total);
        if (n <= 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            cout << "[SmsSender] write 失败: " << strerror(errno) << endl;
            return false;
        }
        total += (size_t)n;
    }
    return true;
}

// 把 HTTP 响应读到字符串里
static bool readResponse(int fd, string& out)
{
    char buf[4096];
    out.clear();

    while (true)
    {
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        if (n < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            cout << "[SmsSender] read 失败: " << strerror(errno) << endl;
            return false;
        }
        if (n == 0)
        {
            break;
        }
        buf[n] = '\0';
        out.append(buf);
    }

    return true;
}

bool SmsSender::sendVCode(const std::string& mobile, const std::string& code)
{
    string content = "您的验证码是：" + code + "。请不要把验证码泄露给其他人。";

    string encodedContent = urlEncode(content);

    // 拼 POST body
    string body = "account=";
    body += IHUYI_ACCOUNT;
    body += "&password=";
    body += IHUYI_PASSWORD;
    body += "&mobile=";
    body += mobile;
    body += "&content=";
    body += encodedContent;

    int sockfd = connectToIhuyi();
    if (sockfd < 0)
    {
        cout << "[SmsSender] 无法连接互亿无线服务器" << endl;
        return false;
    }

    // 拼 HTTP 头
    char header[1024];
    memset(header, 0, sizeof(header));

    int headerLen = snprintf(
        header,
        sizeof(header),
        "POST %s HTTP/1.0\r\n"
        "Host: %s\r\n"
        "Content-Type: application/x-www-form-urlencoded\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n",
        IHUYI_PATH,
        IHUYI_HOST,
        body.size()
    );

    if (headerLen <= 0 || headerLen >= (int)sizeof(header))
    {
        cout << "[SmsSender] 构造 HTTP 头失败" << endl;
        close(sockfd);
        return false;
    }

    // 发 header
    bool ok = writeAll(sockfd, header, (size_t)headerLen);
    if (!ok)
    {
        close(sockfd);
        return false;
    }

    // 发 body
    ok = writeAll(sockfd, body.c_str(), body.size());
    if (!ok)
    {
        close(sockfd);
        return false;
    }

    // 读响应
    string resp;
    ok = readResponse(sockfd, resp);
    close(sockfd);

    if (!ok)
    {
        return false;
    }

    cout << "[SmsSender] 互亿无线响应:" << endl;
    cout << resp << endl;

    // 简单判断是否提交成功：
    // format=json 时，成功会包含 "code":2
    // 有些情况下也可能用 XML：<code>2</code>
    bool success = false;
    if (resp.find("\"code\":2") != string::npos)
    {
        success = true;
    }
    else if (resp.find("<code>2</code>") != string::npos)
    {
        success = true;
    }

    if (success)
    {
        cout << "[SmsSender] 短信提交成功，mobile = " << mobile
            << " code = " << code << endl;
    }
    else
    {
        cout << "[SmsSender] 短信提交失败，mobile = " << mobile
            << " code = " << code << endl;
    }

    return success;
}
