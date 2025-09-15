#include <iostream>
#include <fstream>
#include <string.h>

#include "GetTime.h"
#include "LEDBoard.h"
#include "Log_Message.h"


using namespace std;

LEDB * LEDB::m_Instance = NULL;

// 定义CRC校验码算法所需的fcstab表
static unsigned short fcstab[256]={
0x0000,0x1189,0x2312,0x329b,0x4624,0x57ad,0x6536,0x74bf,0x8c48,0x9dc1,
0xaf5a,0xbed3,0xca6c,0xdbe5,0xe97e,0xf8f7,0x1081,0x0108,0x3393,0x221a,
0x56a5,0x472c,0x75b7,0x643e,0x9cc9,0x8d40,0xbfdb,0xae52,0xdaed,0xcb64,
0xf9ff,0xe876,0x2102,0x308b,0x0210,0x1399,0x6726,0x76af,0x4434,0x55bd,
0xad4a,0xbcc3,0x8e58,0x9fd1,0xeb6e,0xfae7,0xc87c,0xd9f5,0x3183,0x200a,
0x1291,0x0318,0x77a7,0x662e,0x54b5,0x453c,0xbdcb,0xac42,0x9ed9,0x8f50,
0xfbef,0xea66,0xd8fd,0xc974,0x4204,0x538d,0x6116,0x709f,0x0420,0x15a9,
0x2732,0x36bb,0xce4c,0xdfc5,0xed5e,0xfcd7,0x8868,0x99e1,0xab7a,0xbaf3,
0x5285,0x430c,0x7197,0x601e,0x14a1,0x0528,0x37b3,0x263a,0xdecd,0xcf44,
0xfddf,0xec56,0x98e9,0x8960,0xbbfb,0xaa72,0x6306,0x728f,0x4014,0x519d,
0x2522,0x34ab,0x0630,0x17b9,0xef4e,0xfec7,0xcc5c,0xddd5,0xa96a,0xb8e3,
0x8a78,0x9bf1,0x7387,0x620e,0x5095,0x411c,0x35a3,0x242a,0x16b1,0x0738,
0xffcf,0xee46,0xdcdd,0xcd54,0xb9eb,0xa862,0x9af9,0x8b70,0x8408,0x9581,
0xa71a,0xb693,0xc22c,0xd3a5,0xe13e,0xf0b7,0x0840,0x19c,0x2b52,0x3adb,
0x4e64,0x5fed,0x6d76,0x7cff,0x9489,0x8500,0xb79b,0xa612,0xd2ad,0xc324,
0xf1bf,0xe036,0x18c1,0x0948,0x3bd3,0x2a5a,0x5ee5,0x4f6c,0x7df7,0x6c7e,
0xa50a,0xb483,0x8618,0x9791,0xe32e,0xf2a7,0xc03c,0xd1b5,0x2942,0x38cb,
0x0a50,0x1bd9,0x6f66,0x7eef,0x4c74,0x5dfd,0xb58b,0xa402,0x9699,0x8710,
0xf3af,0xe226,0xd0bd,0xc134,0x39c3,0x284a,0x1ad1,0x0b58,0x7fe7,0x6e6e,
0x5cf5,0x4d7c,0xc60c,0xd785,0xe51e,0xf497,0x8028,0x91a1,0xa33a,0xb2b3,
0x4a44,0x5bcd,0x6956,0x78df,0x0c60,0x1de9,0x2f72,0x3efb,0xd68d,0xc704,
0xf59f,0xe416,0x90a9,0x8120,0xb3bb,0xa232,0x5ac5,0x4b4c,0x79d7,0x685e,
0x1ce1,0x0d68,0x3ff3,0x2e7a,0xe70e,0xf687,0xc41c,0xd595,0xa12a,0xb0a3,
0x8238,0x93b1,0x6b46,0x7acf,0x4854,0x59dd,0x2d62,0x3ceb,0x0e70,0x1ff9,
0xf78f,0xe606,0xd49d,0xc514,0xb1ab,0xa022,0x92b9,0x8330,0x7bc7,0x6a4e,
0x58d5,0x495c,0x3de3,0x2c6a,0x1ef1,0x0f78
};
//CRC校验码计算函数
uint16_t LEDB::Pub_CalcCRC(unsigned char *cp, int16_t len) {
	uint16_t fcs = 0xFFFF;
	while (len--)
	  fcs = (fcs >> 8) ^ fcstab[(fcs ^ *cp++) & 0xFF];
	return fcs;
}


int GetUtf8Length(char const *str){
	int cnt[5] = {0};
	while( *str != '\0' ){
		if( *str & 1<<7 ){
			if( *str & (1<<6) ){
				if( *str & (1<<5) ){
					if( *str & (1<<4)){
						cnt[4]++,cnt[0]++,str += 4;
						continue;
					}
					cnt[3]++,cnt[0]++,str += 3;
					continue;
				}
				cnt[2]++,cnt[0]++,str += 2;
				continue;
			}
		}
		cnt[1]++,cnt[0]++,str += 1;
		continue;
	}
	return (cnt[3] * 2) + cnt[1];
}

// 转义函数
void LEDB::escape_frame(unsigned char* frame, int frame_len, unsigned char* escaped_frame, int& escaped_len)
{
	escaped_len = 0; // 添加起始符
	escaped_frame[escaped_len++] = 0xAA; // 遍历帧中的每个字节
	for (int i = 1; i < frame_len - 1; ++i) {
		// 如果字节等于0xAA、0xCC或0xEE，则进行转义
		if (frame[i] == 0xAA){
			escaped_frame[escaped_len++] = 0xEE;
			escaped_frame[escaped_len++] = 0x0A;
		}else if(frame[i] == 0xCC){
			escaped_frame[escaped_len++] = 0xEE;
			escaped_frame[escaped_len++] = 0x0C;
		}else if(frame[i] == 0xEE){
			escaped_frame[escaped_len++] = 0xEE;
			escaped_frame[escaped_len++] = 0x0E;
		}else {
			escaped_frame[escaped_len++] = frame[i];
		}
	}
	// 添加结束符
	escaped_frame[escaped_len++] = 0xCC;
	//hex_message(INFO, "转义前", frame, frame_len);
	//hex_message(INFO, "转义后", escaped_frame, escaped_len);
}

LEDB::LEDB()
{
	mode = 0;
	Relay = false;
	Switch = -1;
	comm = NULL;
	Textini = new IniFile();

	TextiniFilename 	= "play088.lst";
	DisplayArea1        = "0,0,128,32";
	DisplayArea2        = "0,32,128,32";
	DisplayFont         = "hthei";
	DisplayFontSize     = "24";
	DisplayFontStyle    = "0,2,2,0,0";
	DisplayColor        = "ffff00";
	DisplayBackGround   = "00000000";
	DisplaySpecially    = "0";
	DisplaySpeciallyCfg = "1,100,1";
	DisplayEnd          = "0,0,0,0,0,0";
}
LEDB::~LEDB()
{
	LEDBoardExit();
}

LEDB *LEDB::getInstance()
{
	if(m_Instance == NULL) {
		m_Instance = new LEDB();
	}
	return m_Instance;
}
bool LEDB::LEDBoardConfig()
{
	string sParas = IniFile::getInstance()->GetStringValue("LEDBoard", "devpath", "192.168.1.5,5000");

	string strParam = sParas;
	devIp = strParam.substr(0, strParam.find_first_of(','));
	if(devIp.length() <= 0){
		log_message(ERROR, "获取LED情报板配置IP错误");
		return false;
	}
	strParam = strParam.substr(devIp.length() + 1, strParam.length() - devIp.length() - 1);
	string Port = strParam.substr(0, strParam.find_first_of(','));
	if(Port.length() <= 0){
		log_message(ERROR, "获取LED情报板配置端口号错误");
		return false;
	}
	devPort = atoi(Port.c_str());
	return true;
}

//初始化LED情报板设备
bool LEDB::LEDBoardInit()
{
	if (LEDBoardConfig() == false){
		return false;
	}
	comm = CommManage::GetInstance().CreatComm(1, devIp.c_str(), devPort);
	if(comm == NULL){
		log_message(INFO, "打开LED情报板设备失败");
		return false;
	}
	Textini->Load(TextiniFilename);
	Textini->SetIntValue("all", "items", 1);
	Textini->SetStringValue("item1", "txtext1", "0,0,128,32,hthei,24,0,2,2,0,0,ffff00,00000000,1,1,100,1,车道维护,0,0,0,0,0,0");
	Textini->SetStringValue("item1", "txtext2", "0,32,128,32,hthei,24,0,2,2,0,0,ff0000,00000000,1,1,100,1,车道关闭,0,0,0,0,0,0");
	Textini->SetStringValue("item1", "info", "128,64");
	Textini->Save();
	log_message(INFO, "打开LED情报板 [%s : %d] 成功", devIp.c_str(), devPort);
	LedTread = std::thread(LEDBoardReplyThread, this);
	return true;
}

bool LEDB::LEDBoardReply(unsigned int TimeOut)
{
	double time_consumed;
	struct timespec t_start, t_end;
	memset(&t_start, 0, sizeof(t_start));
	clock_gettime(CLOCK_MONOTONIC, &t_start);

	while(1){
		memset(&t_end, 0, sizeof(t_end));
		clock_gettime(CLOCK_MONOTONIC, &t_end);
		time_consumed = Run_SysTimecnt(&t_start, &t_end);
		if(time_consumed > TimeOut){
			log_message(ERROR, "情报板 [%s] 超时未返回数据 %.03fms", devIp.c_str(), time_consumed);
			return false;
		}
		if(Relay == true){
			return true;
		}
		continue;
	}
	return false;
}
//LED情报板本板继电器开关控制
bool LEDB::LEDBoardSetRelay(int Status)
{
	int pos = 0;
	unsigned char status_data[128] = {0};

	status_data[pos++] = 0xAA;  //诺瓦协议起始符

	status_data[pos++] = 0xFF;  //设备地址（默认）
	status_data[pos++] = 0xFF;

	status_data[pos++] = 0x84;  //情报板本板继电器控制指令

	if(Status){
		status_data[pos++] = 0x01;  //  开启电源
	}else{
		status_data[pos++] = 0x02;  //  关闭电源
	}

	status_data[pos++] = 0xCC;  //诺瓦协议结束符

	unsigned char escaped_data[256 * 2] = {0};  // 对数据帧进行转义
	int escaped_len = 0;
	escape_frame(status_data, pos, escaped_data, escaped_len);

	uint16_t crc = Pub_CalcCRC(escaped_data, escaped_len);  // 计算CRC校验码
	escaped_data[escaped_len++] = crc & 0xFF;
	escaped_data[escaped_len++] = (crc >> 8) & 0xFF;

	mode = 0x85;
	Relay = false;

	comm->Write(escaped_data, escaped_len);
	hex_message(INFO, "LED情报板继电器开关控制:", escaped_data, escaped_len);
	return LEDBoardReply(500);
}

//LED屏体开关控制
bool LEDB::LEDBoardSwitch(int Status)
{
	if (Switch == Status) {
		return true;
	}else {
		Switch = Status;
	}
	int pos = 0;
	unsigned char escaped_data[256] = {0};
	unsigned char status_data[128] = {0};

	status_data[pos++] = 0xAA;  //诺瓦协议起始符

	status_data[pos++] = 0xFF;  //设备地址（默认）
	status_data[pos++] = 0xFF;

	status_data[pos++] = 0x05;  //屏体开关控制指令

	if(Status){
		status_data[pos++] = 0x01;  //屏体打开
		log_message(TRACE, "打开情报板");
	}else{
		status_data[pos++] = 0x02;  //屏体关闭
		log_message(TRACE, "关闭情报板");
	}
	status_data[pos++] = 0xCC;  //诺瓦协议结束符

	int escaped_len = 0;
	escape_frame(status_data, pos, escaped_data, escaped_len);
	pos = escaped_len;
	uint16_t crc = Pub_CalcCRC(escaped_data, escaped_len);  // 计算CRC校验码
	escaped_data[escaped_len++] = crc & 0xFF;
	escaped_data[escaped_len++] = (crc >> 8) & 0xFF;

	mode = 0x06;
	Relay = false;
	comm->Write(escaped_data, escaped_len);
	hex_message(INFO, "LED情报板屏幕开关控制:", escaped_data, escaped_len);
	return LEDBoardReply(500);
}

//LED屏体亮度控制
bool LEDB::LEDBoardBright(int Mode, int Size)
{
	int pos = 0;
	unsigned char escaped_data[256] = {0};
	unsigned char status_data[128] = {0};

	status_data[pos++] = 0xAA;  //诺瓦协议起始符

	status_data[pos++] = 0xFF;  //设备地址(默认)
	status_data[pos++] = 0xFF;

	status_data[pos++] = 0x07;  //亮度控制指令

	status_data[pos++] = Mode;  //选择亮度控制方式
	if (Mode == 2){
		status_data[pos++] = Size;  //亮度值
	}
	status_data[pos++] = 0xCC;  //诺瓦协议结束符

	int escaped_len = 0;
	escape_frame(status_data, pos, escaped_data, escaped_len);
	pos = escaped_len;
	uint16_t crc = Pub_CalcCRC(escaped_data, escaped_len);  // 计算CRC校验码
	escaped_data[escaped_len++] = crc & 0xFF;
	escaped_data[escaped_len++] = (crc >> 8) & 0xFF;

	mode = 0x08;
	Relay = false;
	comm->Write(escaped_data, escaped_len);
	hex_message(INFO, "LED情报板亮度控制:", escaped_data, escaped_len);
	return LEDBoardReply(500);
}

//LED情报板播放指定列表
bool LEDB::LEDBoardPlayspecially(uint8_t Playlist_Num)
{
	int pos = 0;
	unsigned char escaped_data[256] = {0};
	unsigned char command_data[128] = {0};

	command_data[pos++] = 0xAA;  //诺瓦协议起始符

	command_data[pos++] = 0xFF;  //设备地址(默认)
	command_data[pos++] = 0xFF;

	command_data[pos++] = 0x1B;  //发送指定列表指令

	command_data[pos++] = Playlist_Num;

	command_data[pos++] = 0xCC;    // 诺瓦协议结束符

	int escaped_len = 0;
	escape_frame(command_data, pos, escaped_data, escaped_len);
	pos = escaped_len;
	uint16_t crc = Pub_CalcCRC(escaped_data, escaped_len);  // 计算CRC校验码
	escaped_data[escaped_len++] = crc & 0xFF;
	escaped_data[escaped_len++] = (crc >> 8) & 0xFF;

	mode = 0x1C;
	Relay = false;
	comm->Write(escaped_data, escaped_len);
	hex_message(INFO, "LED情报板指定列表控制:", escaped_data, escaped_len);
	return LEDBoardReply(500);
}

bool LEDB::LEDBoardSendFilename(const char* Filename, int FilenameLen, int blockLen)
{
	unsigned int pos = 0;
	unsigned char file_data[256] = {0};  // 假设文件名最长为254字节

	file_data[pos++] = 0xAA;  //诺瓦协议起始符

	file_data[pos++] = 0xFF;  //设备地址(默认)
	file_data[pos++] = 0xFF;

	file_data[pos++] = 0x11;  //发送文件名控制指令

	file_data[pos++] = blockLen % 256;
	file_data[pos++] = blockLen / 256;

	memcpy(file_data + pos, Filename, FilenameLen);// 将文件名拷贝到数据帧中
	pos += FilenameLen;

	file_data[pos++] = 0xCC;    // 诺瓦协议结束符

	unsigned char escaped_data[256 * 2] = {0};  // 对数据帧进行转义
	int escaped_len = 0;
	escape_frame(file_data, pos, escaped_data, escaped_len);

	uint16_t crc = Pub_CalcCRC(escaped_data, escaped_len);  // 计算CRC校验码
	escaped_data[escaped_len++] = crc & 0xFF;
	escaped_data[escaped_len++] = (crc >> 8) & 0xFF;

	mode = 0x12;
	Relay = false;
	comm->Write(escaped_data, escaped_len);
	hex_message(INFO, "LED情报板发送文件名控制:", escaped_data, escaped_len);
	return LEDBoardReply(500);
}

bool LEDB::LEDBoardSendFileData(int FileBock, void* FileData, int FileDataLen)
{
	unsigned int pos = 0;
	unsigned char file_data[1024] = {0}; // 假设数据内容最大长度为1024字节

	file_data[pos++] = 0xAA;   //诺瓦协议起始符

	file_data[pos++] = 0xFF;   //设备地址(默认)
	file_data[pos++] = 0xFF;

	file_data[pos++] = 0x13;   //发送文件内容控制指令

	file_data[pos++] = FileBock % 256;   //块号
	file_data[pos++] = FileBock / 256;

	memcpy(file_data + pos, FileData, FileDataLen); // 将数据内容拷贝到数据帧中
	pos += FileDataLen;

	file_data[pos++] = 0xCC;    // 诺瓦协议结束符

	unsigned char escaped_data[256 * 2] = {0};  // 对数据帧进行转义
	int escaped_len = 0;
	escape_frame(file_data, pos, escaped_data, escaped_len);

	uint16_t crc = Pub_CalcCRC(escaped_data, escaped_len);  // 计算CRC校验码
	escaped_data[escaped_len++] = crc & 0xFF;
	escaped_data[escaped_len++] = (crc >> 8) & 0xFF;

	mode = 0x14;
	Relay = false;
	comm->Write(escaped_data, escaped_len);
	hex_message(INFO, "LED情报板发送文件内容控制:", escaped_data, escaped_len);
	return LEDBoardReply(500);
}

bool LEDB::LEDBoardModifyText(int Line, int FontColor, int FontSize, std::string showText)
{
	std::string TxtextN;

	int DisplayFontSize;
	switch (FontColor){
		case 1:
			DisplayColor = "00ff00";  // 绿色
			break;
		case 2:
			DisplayColor = "ff0000";  // 红色
			break;
		case 3:
			DisplayColor = "ffff00";  // 黄色
			break;
		default:
			log_message(INFO, "字体颜色设置出错，使用默认字体颜色[绿色]");
			DisplayColor = "00ff00";   // 默认绿色
			break;
	}

	if((FontSize > 0) &&(FontSize < 9)){
		DisplayFontSize = 3 * FontSize;
	}else{
		DisplayFontSize = 23;
		log_message(INFO, "字体大小设置出错，使用默认字体大小[8]");
	}

	if(showText == "车道关闭"){
	}else if(showText == "ETC车道"){
	}else if(showText == "ETC专用"){
	}else if(showText == "ETC自助"){
	}else if(showText == "ETC/人工车道"){
		showText = "ETC人工";
	}else{
		int Len = GetUtf8Length(showText.c_str());
		if(Len > 10){
			int size = 128 / Len;
			Len = size * 2;
			if(DisplayFontSize > Len){
				DisplayFontSize = Len;
				log_message(INFO, "需要显示的内容长度较大，自适应更改显示大小为 [%d]", DisplayFontSize);
			}
		}
	}

	if(Line == 1){
		TxtextN = DisplayArea1 + "," + DisplayFont + "," + std::to_string(DisplayFontSize) + "," + DisplayFontStyle + "," + DisplayColor + "," + DisplayBackGround + "," + DisplaySpecially + "," + DisplaySpeciallyCfg + "," + showText + "," + DisplayEnd;
		Textini->SetStringValue("item1", "txtext1", TxtextN);
	}else if(Line == 2){
		TxtextN = DisplayArea2 + "," + DisplayFont + "," + std::to_string(DisplayFontSize) + "," + DisplayFontStyle + "," + DisplayColor + "," + DisplayBackGround + "," + DisplaySpecially + "," + DisplaySpeciallyCfg + "," + showText + "," + DisplayEnd;
		Textini->SetStringValue("item1", "txtext2", TxtextN);
	}

	return Textini->Save();
}
bool LEDB::LEDBoardShowText()
{
    int Len;
	unsigned char FileData[1024] = {0};
	if (LEDBoardSendFilename(TextiniFilename.c_str(), TextiniFilename.length(), sizeof(FileData)) == false){
		return false;
	}

	int fp = open(TextiniFilename.c_str(), O_RDONLY);
	if (fp < 0) {
		log_message(ERROR, "打开本地节目单[%s]失败: %s", TextiniFilename.c_str(), strerror(errno));
		return false;
	}

	log_message(INFO, "打开并读取本地节目单内容...");
	lseek(fp, 0, SEEK_SET);
	for(int i = 1; ; i++){
		Len = read(fp, FileData, sizeof(FileData));
		if (Len < 0){
			log_message(ERROR, "读取本地节目单[%s]文件内容失败: %s", TextiniFilename.c_str(), strerror(errno));
			close(fp);
			return false;
		}else if (Len < sizeof(FileData)){
			if(LEDBoardSendFileData(i, FileData, Len) == false){
				log_message(ERROR, "发送本地节目单[%s]文件内容失败.", TextiniFilename.c_str());
				close(fp);
				return false;
			}
            log_message(INFO, "读取本地节目单内容到文件尾");
			break;
		}else if(Len == sizeof(FileData)){
			if(LEDBoardSendFileData(i, FileData, Len) == false){
				log_message(ERROR, "发送本地节目单[%s]文件内容失败.", TextiniFilename.c_str());
				close(fp);
				return false;
			}
		}else if(Len == 0){
			log_message(INFO, "上次读取本地节目单内容到文件尾刚好满足一个块大小, 补发一个空的数据");
			if(LEDBoardSendFileData(i, FileData, 0) == false){
				log_message(ERROR, "发送本地节目单[%s]文件内容失败.", TextiniFilename.c_str());
				close(fp);
				return false;
			}
			break;
		}

		log_message(INFO, "读取 [%s] %d个字节: %s", TextiniFilename.c_str(), Len, strerror(errno));
		log_message(INFO, "内容为: %s", (char *)FileData);
	}
	close(fp);
	return LEDBoardPlayspecially(88);
}

bool LEDB::CommunicationAnalysis(unsigned char *Cmd, int CmdLen)
{
	hex_message(INFO, "折叠屏返回数据:", Cmd, CmdLen);
	switch(Cmd[3]){
		case 0x06:
			if (Cmd[4] != 0x01){
				log_message(WARN, "LED折叠屏开关屏幕失败");
				return false;
			}
			break;
		case 0x08:
			if (Cmd[4] != 0x01){
				log_message(WARN, "LED折叠屏控制亮度失败");
				return false;
			}
			break;
		case 0x12:
			if (Cmd[4] == 0x00) {
				log_message(WARN, "LED折叠屏下发文件名错误");
				return false;
			}else if(Cmd[4] == 0x02){
				log_message(WARN, "LED折叠屏下发文件名错误: 文件名已存在");
				return false;
			}else if (Cmd[4] == 0x01){
				break;
			}else{
				log_message(WARN, "LED折叠屏下发文件名错误: 未知错误");
				return false;
			}
			break;
		case 0x14:
			if (Cmd[4] != 0x01) {
				log_message(WARN, "LED折叠屏下发文件内容失败");
				return false;
			}
			break;
		case 0x1C:
			if (Cmd[4] != 0x01){
				log_message(WARN, "LED折叠屏控制亮度失败");
				return false;
			}
			break;
		case 0x85:
			if (Cmd[4] != 0x01) {
				log_message(WARN, "LED折叠屏控制继电器开关失败");
				return false;
			}
			break;
		case 0xF9:
			if (Cmd[4] != 0x01){
				log_message(WARN, "LED折叠屏发送文件失败");
				return false;
			}
			log_message(INFO, "LED折叠屏发送文件内容控制完毕");
			Relay = true;
			break;
		case 0xFF:
			if (Cmd[4] == 0){
				log_message(WARN, "LED折叠屏发送数据帧小于最低长度7");
			}else if(Cmd[4] == 1){
				log_message(WARN, "LED折叠屏发送数据帧CRC校验失败");
			}else if(Cmd[4] == 1){
				log_message(WARN, "LED折叠屏发送数据帧DES密码错误");
			}else if(Cmd[4] == 1){
				log_message(WARN, "LED折叠屏发送数据帧转义符0xEE使用错误");
			}else{
				log_message(WARN, "LED折叠屏返回未知错误");
			}
			return false;
		default:
			hex_message(INFO, "LED折叠屏返回未知别指令", Cmd, CmdLen);
			return false;
	}
	if(mode == Cmd[3]) {
		Relay = true;
	}
	return true;
}

// 处理LED情报板下发文件的返回数据帧,判断异常情况
void LEDBoardReplyThread(LEDB *myLed)
{
	int i;
	int ret, Index1 = -1, Index2 = 0, pos = 0;
	int Command_Len = 0, Frame_Data_Len = 0;
	unsigned char Recv_Data_Min[2048];
	unsigned char Recv_Data[2048];
	unsigned char Recv_Data_bak[2048];

	while(1){
		if (myLed->comm->GetStatus() == false){
			sleep(1);
			continue;
		}
		ret = myLed->comm->Read(Recv_Data_Min, sizeof(Recv_Data_Min));
		if(ret <= 0){
			log_message(ERROR, "recv 返回值 [%d] 错误描述 [%s]", ret, strerror(errno));
			log_message(ERROR, "断开与情报板连接，等待重连...");
			myLed->comm->Close();
			continue;
		}

		if(pos > 1024){
			Index1 = -1, Index2 = 0, pos = 0, Command_Len = 0, Frame_Data_Len = 0;
			log_message(INFO, "接收情报板数据缓冲区已满，清空缓冲区.");
			continue;
		}
		//hex_message(INFO, "++", Recv_Data_Min, ret);
		/**将获取到的数据进行保存**/
		memcpy(Recv_Data + pos, Recv_Data_Min, ret);
		pos += ret;
Find_Frame:
		for(i = Index2; i < pos; i++){
			/**找到数据头**/
			if(Recv_Data[i] == 0xAA){
				Index1 = i;
				break;
			}
		}
		if(Index1 < 0){
			/**未找到数据头，清空数据**/
			hex_message(INFO, "--", Recv_Data, pos);
			Index2 = 0;
			pos = 0;
			continue;
		}

		for(i = Index1; i < pos; i++){
			if(Recv_Data[i] == 0xCC){
				Frame_Data_Len = i + 1 + 2;
				break;
			}
			continue;   // 未找到结束符
		}

		if(Frame_Data_Len < 7){
			continue;   // 数据帧长错误
		}else if(Frame_Data_Len < (pos - Index1)){
			/** 大于一帧数据 **/
			Index2 = Index1 + Frame_Data_Len;
		}else{
			/**刚好一帧数据**/
			Index2 = 0;
		}

		//hex_message(INFO, "接收到情报板数据",&Recv_Data[Index1], Frame_Data_Len);
		// 处理
		myLed->CommunicationAnalysis(&Recv_Data[Index1], Frame_Data_Len);		//传入数据帧与数据帧长度

		Frame_Data_Len = 0;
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

		if(pos < 7){
			/**不够完整的帧**/
			continue;
		}
		goto Find_Frame;
	}
}
//退出LED屏幕显示
bool LEDB::LEDBoardExit()
{
	if(comm != NULL){
		delete comm;
	}
	comm = NULL;
	if(LedTread.joinable()){
		LedTread.join();
	}
	return true;
}
