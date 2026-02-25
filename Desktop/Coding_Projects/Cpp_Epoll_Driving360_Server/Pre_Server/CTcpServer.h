#pragma once
#include "CHostAddress.h"
#include "CBaseSocket.h"
#include <iostream>
#include <unistd.h>
using namespace std;

class CTcpServer :
    public CBaseSocket
{
public:
    CTcpServer(unsigned short port, int type, int sin_family = AF_INET, int protocol = 0);
    ~CTcpServer();

    CHostAddress*  getAddress();
    void setAddress(CHostAddress* address);

    // 通过 CBaseSocket 继承
    virtual void work() override;

private:
    CHostAddress* address;

   
};

