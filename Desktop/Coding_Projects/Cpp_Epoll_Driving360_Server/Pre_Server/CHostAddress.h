#pragma once
#include<sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
class CHostAddress
{
public:
	CHostAddress(unsigned short port, unsigned int ip = INADDR_ANY);
	~CHostAddress();
	
	unsigned short getPort();
	void setPort(unsigned short port);

	unsigned int getIp();
	void setIp(unsigned int ip);

	struct sockaddr* getAddr();
	struct sockaddr_in gteAddr_in();

	int getLength();

private:
	unsigned short port;
	unsigned int ip;
	struct sockaddr_in addr;
	int length;
};

