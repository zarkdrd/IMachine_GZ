/*************************************************************************
    > File Name: include/CloseMachine.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-05-14
 *************************************************************************/

#ifndef _INCLUDE_CLOSEMACHINE_H_
#define _INCLUDE_CLOSEMACHINE_H_

#include "CommManage.h"

class CloseMachine{
    public:
        CloseMachine();
        ~CloseMachine();

        static CloseMachine *getInstance();
        bool CloseMachineConfig();
        bool CloseMachineInit();
        bool CloseMachineControl(int type, int status);
        bool CloseMachineReply(unsigned int timeout, unsigned char *Cmd, int CmdLen);
        bool CloseMachineExit();

    private:
        string  devIp;
        int     devPort;
        unsigned char TxSEQ;
        class 	Communication *comm;
        static  CloseMachine *m_Instance;
};



#endif //_INCLUDE_CLOSEMACHINE_H_
