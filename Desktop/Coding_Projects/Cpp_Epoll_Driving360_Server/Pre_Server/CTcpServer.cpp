#include "CTcpServer.h"

CTcpServer::CTcpServer(unsigned short port, int type, int sin_family, int protocol)
    :CBaseSocket(type, sin_family, protocol)
{
    this->address = new CHostAddress(port);
}

CTcpServer::~CTcpServer()
{
    delete this->address;
}

CHostAddress* CTcpServer::getAddress()
{
    return this->address;
}

void CTcpServer::setAddress(CHostAddress* address)
{
    this->address = address;
}

void CTcpServer::work()
{
    cout << "CTcpServer::work 执行..." << endl;

	// 解决端口占用异常 address already in use
		// 必须在bind之前设置  当前socketfd端口重用
	int opt_val = 1;
	setsockopt(this->socketfd, SOL_SOCKET, SO_REUSEADDR,
		(const void*)(&opt_val), sizeof(opt_val));

	if (bind(this->socketfd, this->address->getAddr(), this->address->getLength()) == -1)
	{
		perror("bind error");
		return;
	}

	if (listen(this->socketfd, 10) == -1)
	{
		perror("listen error");
		return;
	}

	cout << "服务器网络搭建成功" << endl;

}
