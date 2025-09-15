/*************************************************************************
    > File Name: src/CloseMachine.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-05-14
 ************************************************************************/

#include "GetTime.h"
#include "Log_Message.h"
#include "Get_Inifiles.h"
#include "CloseMachine.h"

CloseMachine *CloseMachine::m_Instance = NULL;

CloseMachine::CloseMachine()
{
    TxSEQ = 0;
    comm = NULL;
}

CloseMachine::~CloseMachine()
{
    if(comm != NULL){
        delete comm;
    }
    comm = NULL;
}

CloseMachine *CloseMachine::getInstance()
{
    if(m_Instance == NULL) {
         m_Instance = new CloseMachine();
    }
    return m_Instance;
}

bool CloseMachine::CloseMachineConfig()
{
    string sParas = IniFile::getInstance()->GetStringValue("CloseMachine", "devpath", "192.168.1.5,5000");

    string strParam = sParas;
    devIp = strParam.substr(0, strParam.find_first_of(','));
    if(devIp.length() <= 0){
        log_message(ERROR, "获取关道机配置IP错误");
        return false;
    }
    strParam = strParam.substr(devIp.length() + 1, strParam.length() - devIp.length() - 1);
    string Port = strParam.substr(0, strParam.find_first_of(','));
    if(Port.length() <= 0){
        log_message(ERROR, "获取关道机配置端口号错误");
        return false;
    }
    devPort = atoi(Port.c_str());
	return true;
}

bool CloseMachine::CloseMachineInit()
{
    if (CloseMachineConfig() == false){
        return false;
    }
	comm = CommManage::GetInstance().CreatComm(1, devIp.c_str(), devPort);
	if(comm == NULL){
		log_message(INFO, "打开关道机设备失败");
		return false;
	}

	log_message(INFO, "打开关道机 [%s : %d] 成功", devIp.c_str(), devPort);
	return true;
}

bool CloseMachine::CloseMachineControl(int type, int status)
{
	bool isTrue;
	unsigned char Cmd[1024];
    unsigned char CmdOpen[]  = {0xFF, 0xFF, 0x00, 0x30, 0x00, 0x00, 0x00, 0x19, 0xCA, 0x66, 0x45, 0xB8, 0x31, 0x00, 0x11, 0x22, 0x33, 0x44, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x00, 0x00, 0x01, 0xF3, 0x00, 0x01, 0x01, 0x60, 0xB7};
    unsigned char CmdClose[] = {0xFF, 0xFF, 0x00, 0x40, 0x00, 0x00, 0x00, 0x19, 0xCA, 0x66, 0x45, 0xB8, 0x3E, 0x00, 0x11, 0x22, 0x33, 0x44, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x00, 0x00, 0x01, 0xF3, 0x00, 0x01, 0x00, 0x1B, 0x35};

    if(status == 0){
		isTrue = comm->Write(CmdClose, sizeof(CmdClose));
	}else{
		isTrue = comm->Write(CmdOpen, sizeof(CmdOpen));
	}

	if(isTrue == true){
		if(comm->Read(Cmd, sizeof(Cmd), 0, 50) > 0){
			log_message(INFO, "操作关道机成功");
		}else{
			log_message(INFO, "操作关道机失败, 关道机无返回");
		}
	}else{
		log_message(INFO, "操作关道机失败，发送数据失败");
	}

    return isTrue;
}


bool CloseMachine::CloseMachineReply(unsigned int timeout, unsigned char *Cmd, int CmdLen)
{
    int ret = 0,pos = 0;
    unsigned char buf[512] = {0};

    double time_consumed;
    struct timespec t_start, t_end;
    memset(&t_start, 0, sizeof(t_start));
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    while(1){
		ret = comm->Read(buf + pos, 512, 0, CmdLen);
		if(ret < 0){
			log_message(ERROR, "获取关道机返回数据失败: %s", strerror(errno));
			return false;
		}else if(ret == 0){
            memset(&t_end, 0, sizeof(t_end));
            clock_gettime(CLOCK_MONOTONIC, &t_end);
			time_consumed = Run_SysTimecnt(&t_start, &t_end);
			if(time_consumed > timeout){
				log_message(ERROR, "获取关道机 [%s : %d] 返回数据超时 %03fms", devIp.c_str(), devPort, time_consumed);
				if(pos > 0){
					hex_message(INFO, "关道机返回数据内容为", buf, ret);
				}
				return false;
			}
			continue;
		}
        pos += ret;
        if (pos < CmdLen){
            continue;
        }

        if(buf[0] == 0x01) {
            log_message(INFO, "关道机返回落杆");
        }else if(buf[0] == 0x02){
            log_message(INFO, "关道机返回落杆");
        }
	}

	return true;
}
bool CloseMachine::CloseMachineExit()
{
    if(comm != NULL){
        delete comm;
    }
    comm = NULL;
    return true;
}
