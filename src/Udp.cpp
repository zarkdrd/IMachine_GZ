/*************************************************************************
    > File Name: src/Udp.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 ************************************************************************/

#include "Udp.h"
#include "Log_Message.h"

UdpClient::UdpClient(string IP, unsigned int Port)
{
    isOpen = false;
    ServerIP = IP;
    _Port = Port;
    addrlen = sizeof(serveraddr);
}

UdpClient::~UdpClient()
{
    Close();
}

bool UdpClient::Open(void)
{
    if(isOpen == false){
        close(sockfd);
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(sockfd < 0){
        log_message(ERROR, "Created socket err: %s", strerror(errno));
        return false;
    }

    bzero(&serveraddr,sizeof(serveraddr));
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_port = htons(_Port);
    serveraddr.sin_addr.s_addr = inet_addr(ServerIP.c_str());

    isOpen = true;

    return true;
}

bool UdpClient::Write(void* buffer, int len)
{
    if(isOpen == false){
        log_message(INFO, "UDP发送数据到 [%s:%u] 失败: 套接字未打开", ServerIP.c_str(), _Port);
        return false;
    }
    if(sendto(sockfd, buffer, len, 0, (struct sockaddr*)&serveraddr, addrlen) < len){
        log_message(INFO, "UDP发送数据到 [%s:%u] 失败：%s", ServerIP.c_str(), _Port, strerror(errno));
        return false;
    }
    return true;
}

int  UdpClient::Read(void* buffer, int len)
{
    int recvLen = recvfrom(sockfd, buffer, len, 0, NULL, NULL);
    if(recvLen < 0){
        log_message(INFO, "UDP接收 [%s:%u] 数据失败：%s", ServerIP.c_str(), _Port, strerror(errno));
    }

    return recvLen;
}

int  UdpClient::Read(void* buffer, int len, int sec, int msec)
{
    fd_set rfds;
    struct timeval tv;
    tv.tv_sec = sec;
    tv.tv_usec = msec * 1000;

    FD_ZERO(&rfds);
    FD_SET(sockfd, &rfds);
    int retval = select(sockfd + 1, &rfds, NULL, NULL, &tv);
    if (retval < 0) {
        log_message(ERROR, "UDP接收 [%s:%u] 数据select失败 : %s", ServerIP.c_str(), _Port, strerror(errno));
        return -1;
    }else if (retval == 0) {
        return 0;
    }

    int recvLen = recvfrom(sockfd, buffer, len, 0, NULL, NULL);
    if(recvLen <= 0){
        log_message(INFO, "UDP接收 [%s:%u] 数据失败：%s", ServerIP.c_str(), _Port, strerror(errno));
    }
    return recvLen;
}

bool UdpClient::Close(void)
{
    isOpen = false;
    close(sockfd);
    return true;
}

bool UdpClient::Clear()
{
    return true;
}

bool UdpClient::GetStatus(void)
{
    return isOpen;
}
