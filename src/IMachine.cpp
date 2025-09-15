/*************************************************************************
    > File Name: src/IMachine.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-4-16
 ************************************************************************/

#include "tts.h"
#include "convert.h"
#include "GetTime.h"
#include "LEDBoard.h"
#include "IMachine.h"
#include "DataCheck.h"
#include "Log_Message.h"
#include "CloseMachine.h"

IMachine::IMachine()
{

};

IMachine::~IMachine()
{
	delete Tcp;
	delete Balustrade_up;
	delete Balustrade_down;
	delete TrafficLed;
	delete Alarm;
	delete FogLed;
	delete CanopyLed;
	delete VehicleDevice1;
	delete VehicleDevice2;
	delete VehicleDevice3;
	delete VehicleDevice4;
	delete VehicleDevice5;
	delete VehicleDevice6;
	delete VehicleDevice7;
	delete VehicleDevice8;
}

/**************************************初始化区*****************************************/
bool IMachine::ReadCfg()
{
	log_message(INFO, "获取配置文件信息...");

	I1 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice1", 0);
	I2 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice2", 0);
	I3 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice3", 0);
	I4 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice4", 0);
	I5 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice5", 0);
	I6 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice6", 0);
	I7 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice7", 0);
	I8 = IniFile::getInstance()->GetIntValue("IOCardIn", "VehicleDevice8", 0);

	O1 = IniFile::getInstance()->GetIntValue("IOCardOut", "Balustrade_up", 0);
	O2 = IniFile::getInstance()->GetIntValue("IOCardOut", "Balustrade_down", 0);
	O3 = IniFile::getInstance()->GetIntValue("IOCardOut", "TrafficLed", 0);
	O4 = IniFile::getInstance()->GetIntValue("IOCardOut", "Alarm", 0);
	O5 = IniFile::getInstance()->GetIntValue("IOCardOut", "CanopyLed", 0);
	O6 = IniFile::getInstance()->GetIntValue("IOCardOut", "FogLed", 0);

	Tcp = new TcpServer(IniFile::getInstance()->GetIntValue("socket", "LocalPort", 9527));

	VehicleDevice1 = new Gpio(I1, IN);
	VehicleDevice2 = new Gpio(I2, IN);
	VehicleDevice3 = new Gpio(I3, IN);
	VehicleDevice4 = new Gpio(I4, IN);
	VehicleDevice5 = new Gpio(I5, IN);
	VehicleDevice6 = new Gpio(I6, IN);
	VehicleDevice7 = new Gpio(I7, IN);
	VehicleDevice8 = new Gpio(I8, IN);

	Balustrade_up = new Gpio(O1, OUT);
	Balustrade_down = new Gpio(O2, OUT);
	TrafficLed = new Gpio(O3, OUT);

	Alarm = new Gpio(O4, OUT);
	CanopyLed = new Gpio(O5, OUT);

	FogLed = new Gpio(O6, OUT);

	log_message(INFO, "读取配置文件成功\n");

	return true;
}

bool IMachine::Init()
{
	ReadCfg();
	log_message(INFO, "初始化设备");

	LEDB::getInstance()->LEDBoardInit();
	QYLED::getInstance()->DisplayOpen();
	CloseMachine::getInstance()->CloseMachineInit();

	if(vehicleThread.joinable() == false){
		vehicleThread = std::thread(VehicleThread, this);
	}

	if(heartThread.joinable() == false){
		heartThread = std::thread(HeartThread, this);
	}

	log_message(INFO, "初始化设备完成...\n");
	return true;
}

bool IMachine::Start()
{
	if(Tcp->Open() == false){
		return false;
	}

	while(1){
		if(Tcp->isOpen == false){
			usleep(100 * 1000);
			continue;
		}
		ReceiveCmd();
	}

	return false;
}

/**************************************线程区*****************************************/
void VehicleThread(class IMachine *myIMachine)
{
	int i;
	int newIOStatus[9] = {0};
	int oldIOStatus[9] = {0};
	unsigned char MsgPack[4];
	unsigned int  txbacknum = 0, TxSEQ = 0;

	unsigned char Cmd[3] = {0};
	Cmd[0] = 0xB1;
	Cmd[2] = 0x00;

	while(1){
		if(myIMachine->Tcp->isOpen == true){
			newIOStatus[1] = myIMachine->VehicleDevice1->GetIOValue();
			newIOStatus[2] = myIMachine->VehicleDevice2->GetIOValue();
			newIOStatus[3] = myIMachine->VehicleDevice3->GetIOValue();
			newIOStatus[4] = myIMachine->VehicleDevice4->GetIOValue();
			newIOStatus[5] = myIMachine->VehicleDevice5->GetIOValue();
			newIOStatus[6] = myIMachine->VehicleDevice6->GetIOValue();
			newIOStatus[7] = myIMachine->VehicleDevice7->GetIOValue();
			newIOStatus[8] = myIMachine->VehicleDevice8->GetIOValue();
			for(i = 1; i < 9; i++){
				if((newIOStatus[i] != -1) && (newIOStatus[i] != oldIOStatus[i])){
					TxSEQ = (TxSEQ == 0X09) ? 0X01 : (TxSEQ + 1);
					txbacknum = (txbacknum >= 65535) ? 0X01 : (txbacknum + 1);

					MsgPack[0]   = (txbacknum >> 24) & 0xFF;
					MsgPack[1]	 = (txbacknum >> 16) & 0xFF;
					MsgPack[2]	 = (txbacknum >>  8) & 0xFF;
					MsgPack[3]	 = (txbacknum >>  0) & 0xFF;
					Cmd[1] = newIOStatus[i];

					myIMachine->CommunicationSend(i, TxSEQ, MsgPack, 0X21, Cmd, 3);

					oldIOStatus[i] = newIOStatus[i];
				}
			}
		}else{
			for(int i = 0; i < 8; i++){
				oldIOStatus[i] = -1;
			}
		}
		usleep(10 * 1000);
	}
}

void HeartThread(class IMachine *myIMachine)
{
	int CmdLen = 0;
	unsigned char MsgPack[4];
	unsigned char Cmd[512] = {0};
	unsigned int  txbacknum = 0, TxSEQ = 0;

	Cmd[CmdLen++] = 0xAB;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x00;		// 车道控制器系统版本
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x01;

	Cmd[CmdLen++] = 0x09;

	Cmd[CmdLen++] = 0x11;		//电动栏杆机
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x12;		//通行信号灯
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x13;		//雾灯
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x14;		//天棚信号灯
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x15;		//报警器灯
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x21;		//光栅/线圈
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x31;		//费额显示屏
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x32;		//LED 情报板
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x44;		//手动栏杆机
	Cmd[CmdLen++] = 0x01;
	Cmd[CmdLen++] = 0x00;
	Cmd[CmdLen++] = 0x00;

	Cmd[CmdLen++] = 0x00;		//填充保留

	while(1){
		if (myIMachine->Tcp->isOpen == false) {
			sleep(1);
			continue;
		}

		TxSEQ = (TxSEQ == 0X09) ? 0X01 : (TxSEQ + 1);
		txbacknum = (txbacknum >= 65535) ? 0X01 : (txbacknum + 1);

		MsgPack[0]   = (txbacknum >> 24) & 0xFF;
		MsgPack[1]	 = (txbacknum >> 16) & 0xFF;
		MsgPack[2]	 = (txbacknum >>  8) & 0xFF;
		MsgPack[3]	 = (txbacknum >>  0) & 0xFF;

		myIMachine->CommunicationSend(0x01, TxSEQ, MsgPack, 0x00, Cmd, CmdLen);

		sleep(9);
	}
}

/**************************************指令帧区*****************************************/
void Balustrade_Thread(class IMachine *myIMachine)
{
	sleep(1);
	myIMachine->Balustrade_up->SetOff();
	myIMachine->Balustrade_down->SetOff();
}
//电动栏杆机指令帧
int  IMachine::BalusTrade(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	if (balustradeThread.joinable()){
		balustradeThread.join();
	}

	hex_message(INFO, "电动栏杆机指令帧: ", Cmd, CmdLen);
	memcpy(Oput, Cmd, 1);
	if(Cmd[1] == 0x00){
		Balustrade_up->SetOff();
		Balustrade_down->SetOn();
		balustradeThread = std::thread(Balustrade_Thread, this);
		log_message(INFO, "栏杆机: 落杆");
	}else if(Cmd[1] == 0x01){
		Balustrade_up->SetOn();
		Balustrade_down->SetOff();
		balustradeThread = std::thread(Balustrade_Thread, this);
		log_message(INFO, "栏杆机: 抬杆");
	}
	Oput[1] = 0x01;
	return 13;
}

//费显清屏
int  IMachine::DisplayClear(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	memcpy(Oput, Cmd, 1);
	if(Cmd[1] == 0x00){
		QYLED::getInstance()->DisplayClear(0);
		hex_message(INFO, "费显控制->文字清屏",  Cmd, CmdLen);
	}else if(Cmd[1] == 0x01){
		QYLED::getInstance()->DisplayPage(2);
		log_message(INFO, "费显控制->屏幕全红",  Cmd, CmdLen);
	}else if(Cmd[1] == 0x02){
		QYLED::getInstance()->DisplayPage(3);
		log_message(WARN, "费显控制->屏幕全绿",  Cmd, CmdLen);
	}

	Oput[1] = 0x01;
	return 4;
}

//语音播放
int  IMachine::DisplayVoice(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	hex_message(INFO, "语音播放: ", &Cmd[25], CmdLen-10-17);

	int SoundLevel 	= Cmd[26];
	float SoundFee 	= Cmd[27] << 2 | Cmd[28] << 1 | Cmd[29];
	int Weight 		= Cmd[30] << 2 | Cmd[31] << 1 | Cmd[32];
	int VehType 	= Cmd[33];

	char VoiceData[256] = {0};

	switch (Cmd[34])
	{
		case 0xF0:
			memcpy(VoiceData, &Cmd[35], CmdLen-10-17-10);
			TTS::getInstance()->speech_playback(TYPE_GBK, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x00:
			strcpy(VoiceData, "谢谢，祝您一路顺风");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x01:
			strcpy(VoiceData, "谢谢，祝您一路平安");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x02:
			strcpy(VoiceData, "您好，欢迎行驶贵州高速");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x03:
			strcpy(VoiceData, "您好");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x04:
			strcpy(VoiceData, "欢迎光临");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x05:
			strcpy(VoiceData, "余额不足");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x06:
			strcpy(VoiceData, "请充值");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x07:
			sprintf(VoiceData, "应缴%.2f元", SoundFee / 100);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x08:
			sprintf(VoiceData, "余额%.2f元", SoundFee / 100);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x09:
			sprintf(VoiceData, "通行费%.2f元", SoundFee / 100);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x10:
			sprintf(VoiceData, "%d型客车", VehType);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x11:
			sprintf(VoiceData, "%d型货车", VehType);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x12:
			sprintf(VoiceData, "%d型专项作业车", VehType);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x13:
			sprintf(VoiceData, "总重%d吨", Weight);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x14:
			sprintf(VoiceData, "限重%d吨", Weight);
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		case 0x15:
			strcpy(VoiceData, "请出示通行卡");
			TTS::getInstance()->speech_playback(TYPE_UTF8, SoundLevel, VoiceData, strlen(VoiceData));
			break;
		default:
			break;
	}

	Oput[0] = 0xA2;
	Oput[1] = 0x01;
	return 4;
}

//费额显示
int  IMachine::DisplayControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	hex_message(INFO, "费额显示指令帧: ", Cmd, CmdLen + 5);
	memcpy(Oput, Cmd, 5);
	int Colour;
	switch(Cmd[1]){
		case 0x01:	//绿色
			Colour = 0x02;
			break;
		case 0x02:	//红色
			Colour = 0x01;
			break;
		case 0x03:	//黄色
			Colour = 0x03;
			break;
		default:
			log_message(WARN, "费显设置为其他颜色");
			Colour = Cmd[1];
			break;
	}

	int Len = 0;
	int Line = Cmd[5];
	int Font = Cmd[2];
	int ScreenLight = Cmd[3];
	int LineCount = Cmd[4];
	int temp = LineCount;
	int start = 0;
	struct showBuffer ledBuffer;
	std::vector <showBuffer> Buffer;
	Buffer.clear();

	for(int i = 0; i < LineCount; i++){
		start = 5+ (LineCount - temp) * 23;
		int speed =Cmd[start+1];
		int Specially =  Cmd[start+2];
		switch (Specially){
			case 0:
				Specially = 9;
				break;
			case 1:
				Specially = 3;
				break;
			case 2:
				Specially = 4;
				break;
			case 3:
				Specially = 2;
				break;
			case 4:
				Specially = 1;
				break;
			default:
				log_message(INFO, "不支持该显示方式[0x%02X], 设置默认[立即显示]", Specially);
				Specially = 0x09;
				break;
		}

		if(speed == 0x0E || speed == 0x0F){
			speed = 0x00;
		}else if(speed == 0x0C || speed == 0x0D){
			speed = 0x01;
		}else if(speed == 0x0A || speed == 0x0B){
			speed = 0x02;
		}else if(speed == 0x08 || speed == 0x09){
			speed = 0x03;
		}else if(speed == 0x06 || speed == 0x07){
			speed = 0x04;
		}else if(speed == 0x04 || speed == 0x05){
			speed = 0x05;
		}else if(speed == 0x02 || speed == 0x03){
			speed = 0x06;
		}else if(speed == 0x01){
			speed = 0x07;
		}else if(speed == 0x00){
			speed = 0x08;
		}else{
			log_message(INFO, "不支持该显示速度[0x%02X], 设置默认[0x00]", speed);
			speed = 0x00;
		}
		memset(&ledBuffer, 0, sizeof(ledBuffer));
		ledBuffer.Line = Line;
		ledBuffer.Colour = Colour;
		ledBuffer.Specially = Specially;
		ledBuffer.Font = Font;
		ledBuffer.Speed = speed;
		ledBuffer.pBufferLen = 20;
		memcpy(ledBuffer.pBuffer, &Cmd[start+3], 20);
		Buffer.push_back(ledBuffer);
		Line = Cmd[5 + Line * 23];
		temp--;
	}
	QYLED::getInstance()->DisplyShow(Buffer);
	Oput[1] = 0x00;
	return 4;
}

//通行灯指令帧
int  IMachine::TrafficControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	hex_message(INFO, "通行灯指令帧: ", Cmd, CmdLen);
	memcpy(Oput, Cmd, 1);
	if(Cmd[1] == 0x01){
		TrafficLed->SetOn();
		log_message(INFO, "通行灯: 绿");
	}else{
		TrafficLed->SetOff();
		log_message(INFO, "通行灯: 红");
	}
	Oput[1] = 0x01;
	return 4;
}
//报警指令帧
int  IMachine::AlarmControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	hex_message(INFO, "报警指令帧: ", Cmd, CmdLen);
	memcpy(Oput, Cmd, 1);
	if(Cmd[1] == 0x00){
		Alarm->SetOff();
		log_message(INFO, "停止报警...");
	}else if(Cmd[2] == 0x00){
		Alarm->SetOn();
		log_message(INFO, "开始并持续报警...");
	}
	Oput[1] = 0x01;

	return 4;
}

//雨棚灯指令帧
int  IMachine::CanopyLedControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	hex_message(INFO, "雨棚灯指令帧: ", Cmd, CmdLen);
	memcpy(Oput, Cmd, 1);
	if(Cmd[1] == 0x00){
		CanopyLed->SetOff();
		log_message(INFO, "雨棚灯红色X...");
	}else{
		CanopyLed->SetOn();
		log_message(INFO, "雨棚灯绿色箭头...");
	}

	Oput[1] = 0x01;

	return 4;
}

//雾灯指令帧
int  IMachine::FogLightControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	hex_message(INFO, "雾灯指令帧: ", Cmd, CmdLen);
	memcpy(Oput, Cmd, 1);
	if(Cmd[1] == 0x01){
		FogLed->SetOn();
		log_message(INFO, "雾灯: 打开");
	}else{
		FogLed->SetOff();
		log_message(INFO, "雾灯: 关闭");
	}
	Oput[1] = 0x01;
	return 0;
}

//LED情报板指令帧
int  IMachine::LedBoardControl(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	int ledle = 0;
	Oput[1] = 0x00;

	hex_message(INFO, "LED情报板指令帧: ", Cmd, CmdLen + 6);
	memcpy(Oput, Cmd, 1);

	unsigned char Ledbuf[128];
	memset(Ledbuf, 0, sizeof(Ledbuf));

	if(LEDB::getInstance()->LEDBoardSwitch(Cmd[1]) == false){
		return -1;
	}
	if (Cmd[1] == 0x00) {
		Oput[1] = 0x01;
		return 0;
	}

	if(LEDB::getInstance()->LEDBoardBright(2, 255) == false){
		return -1;
	};

	int textLen = Cmd[5];
	char show_text[textLen * 3 + 3] = {0};
	char show_data[textLen + 1] = {0};
	memcpy(show_data, &Cmd[6], textLen);
	charset_convert_GB2312_TO_UTF8(show_data, textLen, show_text, sizeof(show_text));
	log_message(INFO, "情报板显示内容: %s", show_text);

	string strParam = show_text;
	string show_text1 = "", show_text2 = "";

	show_text1 = strParam.substr(0, strParam.find_first_of('|'));
	if(show_text1.length() <= 0){
		show_text1 = "  ";
		LEDB::getInstance()->LEDBoardModifyText(1, Cmd[3], Cmd[4], show_text1);
		log_message(INFO, "获取情报板第一行显示失败, 清除显示");
	}else{
		if(LEDB::getInstance()->LEDBoardModifyText(1, Cmd[3], Cmd[4], show_text1) == false){
			log_message(ERROR, "编辑情报板模板错误");
			return -1;
		}
	}

	if(show_text1.length() < strParam.length()){
		strParam = strParam.substr(show_text1.length() + 1, strParam.length() - show_text1.length() - 1);
		show_text2 = strParam.substr(0, strParam.find_first_of('|'));
		if(show_text2.length() <= 0){
			show_text2 = "  ";
			LEDB::getInstance()->LEDBoardModifyText(2, Cmd[3], Cmd[4], show_text2);
			log_message(INFO, "获取情报板第二行显示失败, 清除显示");
		}else{
			if(LEDB::getInstance()->LEDBoardModifyText(2, Cmd[3], Cmd[4], show_text2) == false){
				log_message(ERROR, "编辑情报板模板错误");
				return -1;
			}
		}
	}else{
		show_text2 = "  ";
		LEDB::getInstance()->LEDBoardModifyText(2, Cmd[3], Cmd[4], show_text2);
		log_message(INFO, "无情报板第二行显示, 清除第二行显示");
	}

	if((show_text1.length() > 0) || (show_text2.length() > 0)){
		if(LEDB::getInstance()->LEDBoardShowText() == true){
			Oput[1] = 0x01;
		}
	}

	return 0;
}

//手动栏杆机指令帧(关道机)
int  IMachine::HandBalusTrade(unsigned char *Cmd, int CmdLen, unsigned char *Oput)
{
	hex_message(INFO, "手动栏杆机指令帧: ", Cmd, CmdLen);
	Oput[0] = Cmd[0];
	if(Cmd[1] == 0x00){
		log_message(INFO, "关道机: 落杆");
	}else if(Cmd[1] == 0x01){
		log_message(INFO, "关道机: 抬杆");
	}
	if(CloseMachine::getInstance()->CloseMachineControl(0xA1, Cmd[1]) == true){
		Oput[1] = 0x01;
	}else{
		Oput[1] = 0x00;
	}

	return 0;
}

//设备控制帧	cmd设备类型编号//mdLen设备帧长度//put空数组
int  IMachine::Analysis(unsigned char *Cmd, int CmdLen, unsigned char *Oput,unsigned char &Type)
{
	int ResultLen = 0;
	int pos = 0;
	if(CmdLen < 1){
		log_message(ERROR, "控制指令帧无内容");
		return 0;
	}
	Type = Cmd[0];
	switch(Cmd[0]){
		case 0x11:			//自动栏杆机
			BalusTrade(&Cmd[pos + 2], 3, &Oput[ResultLen]);			//参数：设备帧数据/设备帧长度//空数组
			ResultLen += 2;		//响应数组下标偏移
			pos += 3;			//接收数组下标偏移
			break;
		case 0x12:			//通行信号灯
			TrafficControl(&Cmd[pos + 2], 3, &Oput[ResultLen]);
			ResultLen += 2;
			pos += 3;
			break;
		case 0x13:			//雾灯
			FogLightControl(&Cmd[pos + 2], 4, &Oput[ResultLen]);
			ResultLen += 2;
			pos += 4;
			break;
		case 0x14:			//天棚信号灯
			CanopyLedControl(&Cmd[pos + 2], 3, &Oput[ResultLen]);
			ResultLen += 2;
			pos += 3;
			break;
		case 0x15:			//报警器灯
			AlarmControl(&Cmd[pos + 2], 4, &Oput[ResultLen]);
			ResultLen += 2;
			pos += 4;
			break;
		case 0x31:			//费额显示屏
			log_message(INFO, "费额显示器");
			DisplayControl(&Cmd[pos + 2], Cmd[pos + 6]*20, &Oput[ResultLen]);	//参数2为显示内容长度
			ResultLen += 2;
			pos += Cmd[pos + 6]*23 + 5 + 1;
			break;
		case 0x32:			//LED 情报板
			LedBoardControl(&Cmd[pos + 2], Cmd[pos + 7], &Oput[ResultLen]);
			ResultLen += 2;
			pos += Cmd[pos + 7] + 1;
			break;
		case 0x44:			//手动栏杆机
			HandBalusTrade(&Cmd[pos + 2], 3, &Oput[ResultLen]);
			ResultLen += 2;
			pos += 3;
			break;
		default:
			hex_message(INFO, "不支持此设备", &Cmd[pos + 1], CmdLen - pos - 1);
			return 0;
	}

	return ResultLen;
}

//设备初始化帧
int  IMachine::DeviceInit(unsigned char *Cmd, int CmdLen,unsigned char *Oput)
{
	log_message(INFO, "初始化设备数量: %d", Cmd[35]);
	Oput[0] = 0xAA;
	Oput[1] = 0x01;
	return 1;
}

/**************************************数据解析区*****************************************/
//解析接收到的数据	Cmd数据帧  CmdLen数据帧长度
void IMachine::CommunicationAnalysis(unsigned char *Cmd, int CmdLen)
{
	int ResultLen;
	unsigned char Type = 0xFF;
	unsigned char Result[2048] = {0};

	unsigned char TxSEQ = Cmd[3];
	unsigned char MsgPack[4];
	memcpy(MsgPack, &Cmd[8], 4);
	switch(Cmd[25]){
		case 0xAA:
			ResultLen = 2;
			hex_message(INFO, "收到初始化请求:", Cmd, CmdLen);
			DeviceInit(Cmd, CmdLen, Result);
			break;
		case 0xA1:
			hex_message(INFO, "收到输出指令:", Cmd, CmdLen);
			ResultLen = Analysis(&Cmd[23], CmdLen - 10 - 17, Result,Type);	//减去数据帧格式
			break;
		case 0xA2:
			ResultLen = 2;
			hex_message(INFO, "收到语音播报指令:", Cmd, CmdLen);
			DisplayVoice(Cmd, CmdLen, Result);
			break;
		case 0xA3:
			ResultLen = 2;
			hex_message(INFO, "收到全屏清除指令:", Cmd, CmdLen);
			DisplayClear(&Cmd[25], 3, Result);
			break;
		default:
			hex_message(ERROR, "不支持此数据帧:", Cmd, CmdLen);
			return;
	}
	CommunicationSend(0x01, TxSEQ, MsgPack, Type ,Result, ResultLen);
}

//响应数据发送
bool IMachine::CommunicationSend(unsigned char Num, unsigned char TxSEQ, unsigned char *Msgpack, unsigned char Type, unsigned char *Cmd, int CmdLen)
{
	int DataLen = 0;
	unsigned char SendData[1024];

	SendData[DataLen++] = 0xFF;
	SendData[DataLen++] = 0xFF;
	SendData[DataLen++] = 0x00;

	SendData[DataLen++] = TxSEQ;
	SendData[DataLen++] = 0x00;
	SendData[DataLen++] = 0x00;

	SendData[DataLen++] = (CmdLen + 17) / 256;
	SendData[DataLen++] = (CmdLen + 17) % 256;

	memcpy(&SendData[DataLen], Msgpack, 4);
	DataLen += 4;

	GetUnixTime8(&SendData[12]);
	DataLen += 8;

	SendData[DataLen++] = 0x00;		//无需应答
	SendData[DataLen++] = 0x00;
	SendData[DataLen++] = 0x64;		//超时时间 2个字节
	SendData[DataLen++] = Type;		//设备类型编号
	SendData[DataLen++] = Num;		//设备序号

	memcpy(&SendData[DataLen], Cmd, CmdLen);
	DataLen += CmdLen;

	unsigned int crc = CRC16(SendData + 2, DataLen - 2);

	SendData[DataLen++] = (crc >> 8) & 0xFF;
	SendData[DataLen++] = crc & 0xFF;

	if(Tcp->WriteByte(SendData, DataLen) == false){
		hex_message(ERROR, "Tcp Send:", SendData, DataLen);
		return false;
	}
	if(SendData[25] == 0xA1){
		switch(SendData[23]){
			case 0x00:
				hex_message(INFO, "上传状态采集指令:", SendData, DataLen);
				break;
			case 0x11:
				hex_message(INFO, "上传自动栏杆机状态:", SendData, DataLen);
				break;
			case 0x12:
				hex_message(INFO, "上传通行灯控制结果:", SendData, DataLen);
				break;
			case 0x13:
				hex_message(INFO, "上传雾灯控制结果:", SendData, DataLen);
				break;
			case 0x14:
				hex_message(INFO, "上传天棚灯控制结果:", SendData, DataLen);
				break;
			case 0x15:
				hex_message(INFO, "上传报警灯控制结果:", SendData, DataLen);
				break;
			case 0x21:
				hex_message(INFO, "上传光栅/线圈控制结果:", SendData, DataLen);
				break;
			case 0x31:
				hex_message(INFO, "上传费额显示屏控制结果:", SendData, DataLen);
				break;
			case 0x32:
				hex_message(INFO, "上传LED情报板控制结果:", SendData, DataLen);
				break;
			case 0x44:
				hex_message(INFO, "上传手动栏杆机控制结果:", SendData, DataLen);
				break;
		}
	}else if(SendData[25] == 0xAB){
		//hex_message(INFO, "上传设备状态:", SendData, DataLen);
	}else if(SendData[25] == 0xB1){
		hex_message(INFO, "线圈指令帧:", SendData, DataLen);
	}else if(SendData[25] == 0xAA){
		hex_message(INFO, "响应初始化帧:", SendData, DataLen);
	}else if(SendData[25] == 0xA2){
		hex_message(INFO, "语音播报帧:", SendData, DataLen);
	}else if(SendData[25] == 0xA3){
		hex_message(INFO, "全屏清除帧:", SendData, DataLen);
	}

	return true;
}

//解析数据头与crc校验
bool IMachine::ReceiveCmd()
{
	int i;
	int ret, Index1 = -1, Index2 = 0, pos = 0;
	int Command_Len, Frame_Data_Len;
	unsigned char Recv_Data_Min[2048];
	unsigned char Recv_Data[2048];
	unsigned char Recv_Data_bak[2048];

	while(1){
		ret = Tcp->RecvByte(Recv_Data_Min, sizeof(Recv_Data_Min));
		if(ret <= 0){
			log_message(ERROR, "recv 返回值 [%d] 错误描述 [%s]", ret, strerror(errno));
			log_message(ERROR, "客户端断开连接，等待重连...");
			Tcp->Close();
			return false;
		}

		/**将获取到的数据进行保存**/
		memcpy(Recv_Data + pos, Recv_Data_Min, ret);
		pos += ret;
		if(pos < 2){
			continue;
		}
Find_Frame:
		for(i = Index2; i < pos - 1; i++){
			/**找到数据头**/
			if((Recv_Data[i] == 0xFF) && (Recv_Data[i + 1] == 0xFF)){
				Index1 = i;
				break;
			}
		}
		if(Index1 < 0){
			/**未找到数据头，清空数据**/
			Index2 = 0;
			pos = 0;
			continue;
		}

		if(pos - Index1 < 8){
			continue;
		}else{
			/**获取指令长度**/
			Command_Len = Recv_Data[Index1 + 6] * 256 + Recv_Data[Index1 + 7];
		}

		if((Command_Len + 10) > (pos - Index1)){
			/**数据帧不完整**/
			continue;
		}else if((Command_Len + 10) < (pos - Index1)){
			/**大于一帧数据**/
			Frame_Data_Len = Command_Len + 10;
			Index2 = Index1 + Frame_Data_Len;
		}else{
			/**刚好一帧数据**/
			Index2 = 0;
			Frame_Data_Len = Command_Len + 10;
		}
		unsigned int crc = CRC16(&Recv_Data[Index1 + 2], Frame_Data_Len - 4);
		char buf[2] = {0};
		buf[0] = (crc >> 8) & 0xFF;
		buf[1] = crc & 0xFF;
		if((((crc >> 8) & 0xFF) == Recv_Data[Index1 + Frame_Data_Len - 2]) || ((crc & 0xFF) == Recv_Data[Index1 + Frame_Data_Len - 1])){
			CommunicationAnalysis(&Recv_Data[Index1], Frame_Data_Len);		//传入数据帧与数据帧长度
		}else{
			/**说明这个数据帧是错的，找第二个头**/
			hex_message(ERROR, "Recv Tcp data err:", &Recv_Data[Index1], Frame_Data_Len);
			for(i = Index1 + 1; i < pos - 1; i++){
				/**找到数据头**/
				if(Recv_Data[i] == 0x7B){
					Index1 = -1;
					Index2 = i;
					goto Find_Frame;
				}
			}
			Index2 = 0;
			pos = 0;
			continue;
		}

		if(Index2 == 0){
			/**无拼帧情况**/
			pos = 0;
			Index1 = -1;
			Index2 = 0;
			memset(Recv_Data, 0, sizeof(Recv_Data));
			continue;
		}

		if(Index2 > 0){
			/**有拼帧情况**/
			pos = pos - Index2;
			memcpy(Recv_Data_bak, Recv_Data + Index2, pos);
			memset(Recv_Data, 0, sizeof(Recv_Data));
			memcpy(Recv_Data, Recv_Data_bak, pos);
		}

		if(pos < 4){
			/**不够完整的帧**/
			Index1 = -1;
			Index2 = 0;
			continue;
		}
		if((Recv_Data[2] + 4) > pos){
			/**帧长度不够**/
			Index1 = -1;
			Index2 = 0;
			continue;
		}
		/**帧长度充足，再次解析帧**/
		Index1 = -1;
		Index2 = 0;
		goto Find_Frame;
	}
}
