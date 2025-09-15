/*************************************************************************
    > File Name: include/TcpClient.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-11-25
 ************************************************************************/

#ifndef _INCLUDE_TCP_H_
#define _INCLUDE_TCP_H_

#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

#include "CommManage.h"

class TcpClient : public Communication{
	public:
		TcpClient(string IP, unsigned short port);
		~TcpClient();

		bool Connect(void);
		virtual bool Open(void) override;
		virtual bool Write(void* buffer, int len) override;
		virtual int  Read(void* buffer, int len) override;
		virtual int  Read(void* buffer, int len, int sec, int msec) override;
		virtual bool Close(void) override;
		virtual bool Clear() override;
		virtual bool GetStatus(void) override;

	public:
		int sockfd;
		volatile bool isOpen;
		volatile bool ThreadStatus;
	private:
		string ServerIP;
		unsigned short _port;
		struct sockaddr_in server;

		int ConnectLen;
		pthread_t sockID;
};

void *ConnectThread(void *arg);

#endif //_INCLUDE_TCP_H_
