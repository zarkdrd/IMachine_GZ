/*************************************************************************
    > File Name: src/Uart.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 ************************************************************************/

#include "Uart.h"
#include "Log_Message.h"

Uart::Uart(string port, unsigned int baudRate)
{
    isOpen = false;
    _port = port;
    _baudRate = SetBaud(baudRate);
}

Uart::~Uart()
{
    Close();
}

speed_t Uart::SetBaud(unsigned int baudRate)
{
    switch (baudRate) {
        case 9600:
            return B9600;
        case 19200:
            return B19200;
        case 38400:
            return B38400;
        case 57600:
            return B57600;
        case 115200:
            return B115200;
        default:
            log_message(INFO, "不存在 [B%d] 波特率选项, 默认使用 [B115200]", baudRate);
            return B115200;
    }
}

bool Uart::Open(void)
{
    if(isOpen){
        Close();
    }
    fd = open(_port.c_str(), O_RDWR | O_NOCTTY);
    if (fd < 0){
        log_message(ERROR, "Open [%s] : %s", _port.c_str(), strerror(errno));
        return false;
    }

    struct termios  myios;
    memset(&myios, 0, sizeof(myios));

    cfsetispeed(&myios, _baudRate);
    cfsetospeed(&myios, _baudRate);

    myios.c_cflag |= CLOCAL;   /**Ignore serial port control line**/
    myios.c_cflag |= CREAD;    /**Set receive flag**/
    myios.c_cflag &= ~CRTSCTS; /**Do not use flow control**/
    myios.c_cflag &= ~CSIZE;; /**Shield other data bits**/
    myios.c_cflag |= CS8;      /**Set 8 data bits**/
    myios.c_cflag &= ~PARENB;  /**Set no parity bit**/
    myios.c_cflag &= ~CSTOPB;  /**Set 1 stop bit**/
    myios.c_oflag &= ~OPOST;   /**No processing, raw data output**/

    myios.c_cc[VTIME] = 0;
    myios.c_cc[VMIN] = 1;

    if (tcsetattr(fd, TCSANOW, &myios) < 0) {
        log_message(ERROR, "Open [%s] tcsetattr : %s", _port.c_str(), strerror(errno));
        return false;
    }

    isOpen = true;
    tcflush(fd, TCIOFLUSH);

    return true;
}

bool Uart::Write(void* buffer, int len)
{
    if(!isOpen){
        log_message(INFO, "写串口 [%s] 数据失败：设备异常或者未打开", _port.c_str());
        return false;
    }

    if(write(fd, buffer, len) < len){
        log_message(ERROR, "写串口 [%s] 数据失败: %s", _port.c_str(), strerror(errno));
        return false;
    }

    return true;
}

int  Uart::Read(void* buffer, int len)
{
    if(!isOpen){
       log_message(INFO, "读取串口 [%s] 数据失败：设备异常或者未打开", _port.c_str());
       return false;
    }
    return read(fd, buffer, len);
}

int  Uart::Read(void* buffer, int len, int sec, int msec)
{
   if(!isOpen){
       log_message(INFO, "读取串口 [%s] 数据失败：设备异常或者未打开", _port.c_str());
       return false;
   }
   fd_set rfds;
   struct timeval tv;
   tv.tv_sec = sec;
   tv.tv_usec = msec * 1000;

   FD_ZERO(&rfds);
   FD_SET(fd, &rfds);
   int retval = select(fd + 1, &rfds, NULL, NULL, &tv);
   if (retval < 0) {
       log_message(ERROR, "串口 [%s] 设置select失败: %s", _port.c_str(), strerror(errno));
       return -1;
   }else if (retval == 0) {
       return 0;
   }

   return read(fd, buffer, len);
}

bool Uart::Close(void)
{
    close(fd);
    isOpen = false;
    return true;
}

bool Uart::Clear()
{
    tcflush(fd, TCIOFLUSH);
    return true;
}

bool Uart::GetStatus(void)
{
    return isOpen;
}

