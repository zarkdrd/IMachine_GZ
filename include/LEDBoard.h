#ifndef _INCLUDE_LEDBOARD_H_
#define _INCLUDE_LEDBOARD_H_

#include <thread>
#include <iostream>
#include "CommManage.h"
#include "Get_Inifiles.h"

class LEDB{
	public:
		LEDB();
		~LEDB();

		uint16_t Pub_CalcCRC(unsigned char *cp, int16_t len);

		static LEDB *getInstance();
		bool LEDBoardConfig();
		bool LEDBoardInit();
		bool LEDBoardReply(unsigned int TimeOut);
		bool LEDBoardSetRelay(int Status);
		bool LEDBoardSwitch(int Status);
		bool LEDBoardBright(int Mode,int Size);
		bool LEDBoardPlayspecially(uint8_t Playlist_Num);
		bool LEDBoardSendFilename(const char* Filename, int FilenameLen, int blockLen);
		bool LEDBoardSendFileData(int FileBock, void* FileData, int FileDataLen);
		bool LEDBoardModifyText(int Line, int FontColor, int FontSize, std::string showText);
		bool LEDBoardShowText();
		bool CommunicationAnalysis(unsigned char *Cmd, int CmdLen);
		void escape_frame(unsigned char *data, int data_len, unsigned char *escaped_data, int &escaped_len);
		bool LEDBoardExit();
	public:
		int 	mode;
		bool 	Relay;
		class 	Communication *comm;
	private:
		string 	devIp;
		int 	devPort;
		std::thread LedTread;
		static  LEDB *m_Instance;
	private:
		int Switch;
		IniFile *Textini;
		std::string TextiniFilename;
		std::string DisplayArea1, DisplayArea2;
		std::string DisplayFont;
		std::string DisplayFontSize;
		std::string DisplayFontStyle;
		std::string DisplayColor;
		std::string DisplayBackGround, DisplaySpecially, DisplaySpeciallyCfg;
		std::string DisplayEnd;
};

void LEDBoardReplyThread(LEDB *myLed);

#endif //_INCLUDE_QYLED_H_
