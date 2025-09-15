/*************************************************************************
    > File Name: include/Uart.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 *************************************************************************/

#ifndef _INCLUDE_UART_H_
#define _INCLUDE_UART_H_

#include <termios.h>
#include "CommManage.h"

class Uart : public Communication{
    public:
        Uart(string port, unsigned int baudRate);
        ~Uart();

        virtual bool Open(void) override;
        virtual bool Write(void* buffer, int len) override;
        virtual int  Read(void* buffer, int len) override;
        virtual int  Read(void* buffer, int len, int sec, int msec) override;
        virtual bool Close(void) override;
        virtual bool Clear() override;
        virtual bool GetStatus(void) override;
    private:
        int fd;
        bool isOpen;
        string _port;
        speed_t _baudRate;
        speed_t SetBaud(unsigned int baudRate);
};

#endif //_INCLUDE_UART_H_
