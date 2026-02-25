#pragma once
#include<sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <iostream>
#include <unistd.h>
using namespace std;

class CBaseSocket
{
public:
	CBaseSocket(int type, int sin_family = AF_INET, int protocol = 0);
	virtual ~CBaseSocket();

	int getSocketfd();

	void startConnect();
	void stopConnect();
	
	virtual void work() = 0;

protected:
	int socketfd;
	int type;
	int sin_family;
	int protocol;
};

