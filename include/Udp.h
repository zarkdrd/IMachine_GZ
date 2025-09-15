/*************************************************************************
    > File Name: include/Udp.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 *************************************************************************/

#ifndef _INCLUDE_UDP_H_
#define _INCLUDE_UDP_H_

#include <iostream>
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

class UdpClient : public Communication{
    public:
        UdpClient(string IP, unsigned int Port);
        ~UdpClient();

        virtual bool Open(void) override;
        virtual bool Write(void* buffer, int len) override;
        virtual int  Read(void* buffer, int len) override;
        virtual int  Read(void* buffer, int len, int sec, int msec) override;
        virtual bool Close(void) override;
        virtual bool Clear() override;
        virtual bool GetStatus(void) override;
    private:
        int sockfd;
        bool isOpen;
        unsigned int _Port;
        string ServerIP;
        socklen_t addrlen;
        struct sockaddr_in serveraddr;
};

#endif //_INCLUDE_UDP_H_
