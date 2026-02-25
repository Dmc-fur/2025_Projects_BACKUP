#include "EpollServer.h"
#include "PreServerIpc.h"
#include <iostream>
using namespace std;

int main()
{
    if (!PreServerIpc::init())
    {
        cout << "IPC 初始化失败，服务器退出" << endl;
        return 0;
    }

    const int port = 10001;
    EpollServer server(port, SOCK_STREAM, 1024);
    cout << "===== 登录测试服务器启动，监听端口 " << port << " =====" << endl;
    server.start();   // 阻塞等待客户端连接

    return 0;
}
