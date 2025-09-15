/*************************************************************************
    > File Name: src/CommManage.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 ************************************************************************/

#include "Udp.h"
#include "Uart.h"
#include "TcpClient.h"
#include "CommManage.h"
#include "Log_Message.h"

Communication* CommManage::CreatComm(int nType, const char* Dev, int Port)
{
    Communication* comm;
    if (nType == 0){
        comm = new Uart(Dev, Port);
    }else if (nType == 1){
        comm = new TcpClient(Dev, Port);
    }else if (nType == 2){
        comm = new UdpClient(Dev, Port);
    }else{
        comm = NULL;
        log_message(INFO, "打开设备 [%s : %d] 失败: %s", Dev, Port, strerror(errno));
    }

    if(comm->Open() == false){
        log_message(ERROR, "打开设备 [%s : %d] 失败", Dev, Port);
    }
	return comm;
}

bool CommManage::CloseComm(void)
{
    return true;
}

CommManage& CommManage::GetInstance()
{
    static CommManage instance;
    return instance;
}
