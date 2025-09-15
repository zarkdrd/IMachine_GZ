/*************************************************************************
    > File Name: include/IMachine.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-11-02
 ************************************************************************/

#ifndef _INCLUDE_IMACHINE_H_
#define _INCLUDE_IMACHINE_H_

#include "QYLED.h"
#include "IODevice.h"
#include "TcpServer.h"
#include "Get_Inifiles.h"

class IMachine{
	public:
		IMachine();
		~IMachine();
		bool ReadCfg();
		bool Init();
		bool Start();
		bool ReceiveCmd();
		int  Analysis(unsigned char *Cmd, int CmdLen, unsigned char *Oput,unsigned char &Type);
		void CommunicationAnalysis(unsigned char *Cmd, int CmdLen);
		bool CommunicationSend(unsigned char Num, unsigned char TxSEQ, unsigned char *Msgpack, unsigned char Type,unsigned char *Cmd, int CmdLen);
	public:
		int  DeviceInit(unsigned char *Cmd, int CmdLen,unsigned char *Oput);		//设备初始化
		int  BalusTrade(unsigned char *Cmd, int CmdLen, unsigned char *Oput);       //自动栏杆机
		int  HandBalusTrade(unsigned char *Cmd, int CmdLen, unsigned char *Oput);   //手动栏杆机
		int  DisplayClear(unsigned char *Cmd, int CmdLen, unsigned char *Oput);     //清屏
		int  DisplayVoice(unsigned char *Cmd, int CmdLen, unsigned char *Oput);     //语音
		int  DisplayControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput);   //费额显示
		int  TrafficControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput);   //通行信号灯
		int  AlarmControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput);     //警报控制
		int  CanopyLedControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput); //天棚信号灯
		int  FogLightControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput);	//雾灯
		int  LedBoardControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput);	//LED情报板
	public:
		class TcpServer *Tcp;
		class Gpio *Balustrade_up, *Balustrade_down;
		class Gpio *VehicleDevice1, *VehicleDevice2, *VehicleDevice3, *VehicleDevice4, *VehicleDevice5, *VehicleDevice6, *VehicleDevice7, *VehicleDevice8;
	private:
		class Gpio *Alarm;
		class Gpio *FogLed;
		class Gpio *CanopyLed;
		class Gpio *TrafficLed;
		int O1, O2, O3, O4, O5, O6, O7, O8, I1, I2, I3, I4, I5, I6, I7, I8;

	private:
		std::thread vehicleThread;
		std::thread heartThread;
		std::thread balustradeThread;
};

void  HeartThread(class IMachine *myIMachine);
void  VehicleThread(class IMachine *myIMachine);
void  Balustrade_Thread(class IMachine *myIMachine);

#endif //_INCLUDE_IMACHINE_H_
