/*************************************************************************
    > File Name: include/QYLED.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 *************************************************************************/

#ifndef _INCLUDE_QYLED_H_
#define _INCLUDE_QYLED_H_

#include <list>
#include <mutex>
#include <thread>
#include <vector>
#include <atomic>

#include "CommManage.h"

struct QYLED_List {
    int ShowMode;
    unsigned int timeOut;                   /* 延时等待显示屏显示 */
    std::vector <unsigned char> ledBuffer;  /* 需要写入显示屏内容缓冲区 */
};

struct showBuffer {
    int Line;       // 行号
    int Font;       // 字体
    int Speed;      // 速度
    int Colour;     // 颜色
    int Specially;  // 特效
    int pBufferLen; // 缓冲区长度
    unsigned char pBuffer[512]; // 显示内容缓冲区
};

class QYLED{
	public:
		QYLED();
		~QYLED();

        bool DisplayConfig(void);
        bool DisplayOpen(void);
        bool DisplayInit(int nType, const char* Dev, int Port);

        bool DisplayReply(int mode, unsigned int timeout);
        bool CommunicationAnalysis(unsigned char *Cmd, int CmdLen);

        bool DisplayPage(int Page); //切换显示页

        /* LED控制板继电器控制 bit: IO位置  Value:   sec: 设置继电器控制多久还原，写0常控 */
        bool DisplaySetRelay(int bit, int Value, int sec);

        /* LED显示屏幕息屏控制 */
        bool DisplaySwitch(int Status); //软开关
        bool DisplayBright(int Mode, int Size); //亮度控制
        bool DisplayFast(std::vector <unsigned char> &Buffer);
        bool DisplaySpecially(std::vector <unsigned char> &Buffer);
        bool DisplyShow(std::vector <showBuffer> &Buffer);
        bool DisplayClear(int Line);
        bool DisplayExit(void);

        bool VoicePlay(int Mode, unsigned char *Data, int Data_Len);
        bool TrafficLed(int Line, int Mode);
	private:
        int nType;                      /* 显示屏通讯方式  串口：0  网口：2 */
        int ledPage;                    /* 当前显示页 */
        int ledMode;                    /* 显示模式：0 - 实时显示；1 - 内码显示 */

        std::string devLed;             /* 费额显示器设备节点地址 */
        std::string sParas;             /* 显示屏通讯参数：串口：设备节点,波特率  网口：IP，端口号*/
        static QYLED *m_Instance;       /* 显示屏单例接口 */

    public:
        int nMode;
        bool LedRelay;
        std::mutex mtx;                     /* 互斥锁 */
        std::thread LedTread;               /* 异步获取费显数据返回 */
        std::thread myThread;               /* 异步写费显线程变量 */
        static QYLED *getInstance();        /* 单例 */
        class Communication *comm;          /* 显示屏通讯接口 */
        std::list <QYLED_List> ledList;     /* 费显控制指令链表 */
        std::atomic <bool> DisplayThread_exit;
};

void DisplayThread(class QYLED *myThread);
void DisplayReplyThread(class QYLED *myLed);

#endif //_INCLUDE_QYLED_H_
