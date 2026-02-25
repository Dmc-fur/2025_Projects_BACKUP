#include "CBaseSocket.h"

CBaseSocket::CBaseSocket(int type, int sin_family, int protocol)
{
    this->type = type;
    this->sin_family = sin_family;
    this->protocol = protocol;

    startConnect();
}

CBaseSocket::~CBaseSocket()
{
}

int CBaseSocket::getSocketfd()
{
    return this->socketfd;
}

void CBaseSocket::startConnect()
{
    this->socketfd = socket(this->sin_family, this->type, this->protocol);
    if (this->socketfd < 0)
    {
        perror("socket error");
        return;
    }
    cout << "CBaseSocket::startConnect执行成功" << endl;
}

void CBaseSocket::stopConnect()
{
    if (this->socketfd > 0)
    {
        close(this->socketfd);
    }
    cout << "CBaseSocket::stopConnect执行成功" << endl;
}
