#include "CHostAddress.h"

CHostAddress::CHostAddress(unsigned short port, unsigned int ip)
{
	this->port = port;
	this->ip = ip;

	this->addr.sin_family = AF_INET;
	this->addr.sin_port = htons(this->port);
	this->addr.sin_addr.s_addr = this->ip;

	this->length = sizeof(this->addr);
}

CHostAddress::~CHostAddress()
{
}

unsigned short CHostAddress::getPort()
{
	return this->port;
}

void CHostAddress::setPort(unsigned short port)
{
	this->port = port;
}

unsigned int CHostAddress::getIp()
{
	return this->ip;
}

void CHostAddress::setIp(unsigned int ip)
{
	this->ip = ip;
}

sockaddr* CHostAddress::getAddr()
{
	return (struct sockaddr*)(&this->addr);
}

sockaddr_in CHostAddress::gteAddr_in()
{
	return this->addr;
}

int CHostAddress::getLength()
{
	return this->length;
}
