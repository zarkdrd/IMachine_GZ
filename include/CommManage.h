/*************************************************************************
    > File Name: include/CommManage.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 *************************************************************************/

#ifndef _INCLUDE_COMMMANAGE_H_
#define _INCLUDE_COMMMANAGE_H_

#include <iostream>

using namespace std;

class Communication{
    public:
        virtual bool Open(void) = 0;
        virtual bool Write(void* buffer, int len) = 0;
        virtual int  Read(void* buffer, int len) = 0;
        virtual int  Read(void* buffer, int len, int sec, int msec) = 0;
        virtual bool Close(void) = 0;
        virtual bool Clear() = 0;
        virtual bool GetStatus(void) = 0;
};

class CommManage{
    public:
        static CommManage& GetInstance();
        Communication *CreatComm(int nType, const char* Dev, int Port);
        bool CloseComm(void);
};


#endif //_INCLUDE_COMMMANAGE_H_
