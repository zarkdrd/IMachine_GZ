/*************************************************************************
    > File Name: src/QYLED.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-11
 ************************************************************************/

#include "QYLED.h"
#include "GetTime.h"
#include "Log_Message.h"
#include "Get_Inifiles.h"

QYLED * QYLED::m_Instance = NULL;

QYLED::QYLED()
{
    ledPage = -1;   // 显示页初值
    ledMode = 1;
    comm = NULL;
    ledList.clear();
}

QYLED::~QYLED()
{
    DisplayExit();
}

QYLED *QYLED::getInstance()
{
    if(m_Instance == NULL) {
         m_Instance = new QYLED();
    }
    return m_Instance;
}

bool QYLED::DisplayConfig(void)
{
    nType = IniFile::getInstance()->GetIntValue("QYLED", "nType", 0);
    ledMode = IniFile::getInstance()->GetIntValue("QYLED", "ledMode", 1);
    sParas = IniFile::getInstance()->GetStringValue("QYLED", "Led", "/dev/ttyS10,115200");
    log_message(INFO, "获取费显配置信息: nType = [%d] sParas = [%s]", nType, sParas.c_str());
    return true;
}

bool QYLED::DisplayOpen(void)
{
    DisplayConfig();
    if((nType != 2) && (nType != 0)){
        log_message(ERROR, "不支持使用除网口和串口之外使用其他方式进行通讯");
        return false;
    }
    string strParam = sParas;
    string sIp1 = strParam.substr(0, strParam.find_first_of(','));
    if(sIp1.length() <= 0){
        log_message(ERROR, "传入参数错误，需要传入设备地址与端口号");
        return false;
    }
    strParam = strParam.substr(sIp1.length() + 1, strParam.length() - sIp1.length() - 1);
    string Port = strParam.substr(0, strParam.find_first_of(','));
    if(Port.length() <= 0){
        log_message(ERROR, "传入参数错误，需要传入设备地址与端口号");
        return false;
    }

    return DisplayInit(nType, sIp1.c_str(), atoi(Port.c_str()));
}

bool QYLED::DisplayInit(int nType, const char* Dev, int Port)
{
    devLed = Dev;
    if(nType == 0){
		if(comm == NULL){
			comm = CommManage::GetInstance().CreatComm(nType, Dev, Port);
		}
    }else{
		if(comm == NULL){
			comm = CommManage::GetInstance().CreatComm(nType, Dev, Port);
		}
    }

    if(comm == NULL){
        log_message(INFO, "打开费显设备失败");
        return false;
    }

    log_message(INFO, "打开费显 [%s : %d] 成功", devLed.c_str(), Port);
    LedTread = std::thread(DisplayReplyThread, this);
    myThread = std::thread(DisplayThread, this);

    usleep(10 * 1000);
    DisplayPage(1);
    DisplayClear(0);

    return true;
}

bool QYLED::DisplayReply(int mode, unsigned int timeout)
{
    nMode = mode;
	double time_consumed;
	struct timespec t_start, t_end;
	memset(&t_start, 0, sizeof(t_start));
	clock_gettime(CLOCK_MONOTONIC, &t_start);

	while(1){
		memset(&t_end, 0, sizeof(t_end));
		clock_gettime(CLOCK_MONOTONIC, &t_end);
		time_consumed = Run_SysTimecnt(&t_start, &t_end);
		if(time_consumed > timeout){
            switch (mode){
                case 0x01:
                    log_message(ERROR, "LED屏切换显示页 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                case 0x02:
                    log_message(ERROR, "LED屏继电器控制 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                case 0x03:
                    log_message(ERROR, "LED屏息屏控制 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                case 0x04:
                    log_message(ERROR, "LED屏亮度控制 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                case 0x05:
                    log_message(ERROR, "LED屏实时显示 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                case 0x06:
                    log_message(ERROR, "LED屏内码显示 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                case 0x07:
                    log_message(ERROR, "LED屏语音播放 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                case 0x08:
                    log_message(ERROR, "LED屏图片点播 [%s] 超时未返回数据 %.03fms", devLed.c_str(), time_consumed);
                    break;
                default:
                    break;
            }
			return false;
		}
		if(LedRelay == true){
			return true;
		}
		continue;
	}
    return comm->GetStatus();
}

bool QYLED::DisplayPage(int Page)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    if (ledPage == Page) {
        return true;
    }
    ledPage = Page;
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    node.ledBuffer.push_back(0x15);     // 数据包总长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0x66);     // 消息类型：显示页切换

    node.ledBuffer.push_back(0x92);     // 发送ID
    node.ledBuffer.push_back(0x79);
    node.ledBuffer.push_back(0x95);
    node.ledBuffer.push_back(0x72);

    node.ledBuffer.push_back(0x02);     // 具体指令长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(Page);     // 选择显示页
    node.ledBuffer.push_back(0xFF - Page);

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 150;
    node.ShowMode = 0x01;
    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();
    log_message(INFO, "切换显示页[%d]", Page);
    return comm->GetStatus();
}

bool QYLED::DisplaySetRelay(int bit, int Value, int sec)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    /* 三个继电器的默认状态设置 */
    static unsigned char Relay[6] = {0xFD, 0x02, 0xFD, 0x02, 0xFD, 0x02};
    if ((bit > 0) && (bit < 4)) {
        if(Value == 0){
            Relay[bit * 2 - 2] = 0xFD;
            Relay[bit * 2 - 1] = 0x02;
        }else if ((Value != 0) && (sec == 0)) {
            Relay[bit * 2 - 2] = 0xFC;
            Relay[bit * 2 - 1] = 0x03;
        }else if ((Value != 0) && (sec != 0)) {
            Relay[bit * 2 - 2] = 0xB0 + (sec * 2);
            Relay[bit * 2 - 1] = 0xFF - Relay[bit * 2 - 2];
        }
    }
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    node.ledBuffer.push_back(0x19);     // 数据包总长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0x61);     // 消息类型：继电器控制

    node.ledBuffer.push_back(0x22);     // 发送ID
    node.ledBuffer.push_back(0x22);
    node.ledBuffer.push_back(0x22);
    node.ledBuffer.push_back(0x22);

    node.ledBuffer.push_back(0x06);     // 具体指令长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    /* 将继电器控制指令写入缓冲区 */
    std::copy_n(Relay, sizeof(Relay), std::back_inserter(node.ledBuffer));

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 150;
    node.ShowMode = 0x02;
    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();

    return comm->GetStatus();
}

bool QYLED::DisplaySwitch(int Status)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    node.ledBuffer.push_back(0x13);     // 数据包总长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    if (Status) {
        node.ledBuffer.push_back(0x51);     // 显示屏开关：开
    } else {
        node.ledBuffer.push_back(0x52);     // 显示屏开关：关
    }

    node.ledBuffer.push_back(0x33);     // 发送ID
    node.ledBuffer.push_back(0x33);
    node.ledBuffer.push_back(0x33);
    node.ledBuffer.push_back(0x33);

    node.ledBuffer.push_back(0x00);     // 具体指令长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 150;
    node.ShowMode = 0x03;

    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();

    return comm->GetStatus();
}

bool QYLED::DisplayBright(int Mode, int Size)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    node.ledBuffer.push_back(0x17);     // 数据包总长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0x76);     // 消息类型：亮度控制

    node.ledBuffer.push_back(0x44);     // 发送ID
    node.ledBuffer.push_back(0x44);
    node.ledBuffer.push_back(0x44);
    node.ledBuffer.push_back(0x44);

    node.ledBuffer.push_back(0x04);     // 具体指令长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(Mode ? 0x01 : 0x02);   // 0x01: 内部亮度控制 0x02: 外部亮度控制
    node.ledBuffer.push_back(0xFF - (Mode ? 0x01 : 0x02));
    node.ledBuffer.push_back(7 -Size);              // 选择亮度大小
    node.ledBuffer.push_back(0xFF - (7 -Size));

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 150;
    node.ShowMode = 0x04;

    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();

    return comm->GetStatus();
}

bool QYLED::DisplayFast(std::vector <unsigned char> &Buffer)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    for (int i = 0; i < 4; i++) {
        node.ledBuffer.push_back(((Buffer.size() + 19) >>  (8 * i)) & 0xFF);   // 数据包总长度
    }


    node.ledBuffer.push_back(0x65);     // 消息类型：实时采集

    node.ledBuffer.push_back(0x55);     // 发送ID
    node.ledBuffer.push_back(0x55);
    node.ledBuffer.push_back(0x55);
    node.ledBuffer.push_back(0x55);

    for (int i = 0; i < 4; i++) {
        node.ledBuffer.push_back((Buffer.size() >>  (8 * i)) & 0xFF);   // 具体指令长度
    }

    std::copy_n(Buffer.data(), Buffer.size(), std::back_inserter(node.ledBuffer));   // 实时采集具体指令内容

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 70;
    node.ShowMode = 0x05;

    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();

    return comm->GetStatus();
}

bool QYLED::DisplaySpecially(std::vector <unsigned char> &Buffer)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    for (int i = 0; i < 4; i++) {
        node.ledBuffer.push_back(((Buffer.size() + 22) >>  (8 * i)) & 0xFF);   // 数据包总长度
    }


    node.ledBuffer.push_back(0x31);     // 消息类型：内码显示

    node.ledBuffer.push_back(0x66);     // 发送ID
    node.ledBuffer.push_back(0x66);
    node.ledBuffer.push_back(0x66);
    node.ledBuffer.push_back(0x66);

    for (int i = 0; i < 4; i++) {
        node.ledBuffer.push_back(((Buffer.size() + 3) >>  (8 * i)) & 0xFF);   // 具体指令长度
    }

    std::copy_n(Buffer.data(), Buffer.size(), std::back_inserter(node.ledBuffer));   // 内码显示具体指令内容

    node.ledBuffer.push_back(0x2D);     // 结束素材标志：通知立即刷新
    node.ledBuffer.push_back(0x31);
    node.ledBuffer.push_back(0x2C);

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 450;
    node.ShowMode = 0x06;

    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();

    return comm->GetStatus();
}

bool QYLED::DisplyShow(std::vector <showBuffer> &Buffer)
{
    DisplayPage(1);
    unsigned char SEQ = 0x01;   // 素材序号
    std::vector <unsigned char> ledBuffer;
    ledBuffer.clear();
    if (ledMode) {
        /* 内码显示 */
        unsigned char UID[9] = {0x30, 0x30, 0x30,0x30, 0x30, 0x30, 0x30, 0x30, 0x30};
        unsigned char Material_length[4] = {0x13, 0x00, 0x00, 0x00};
        unsigned char Starting_and_ending_time[12] = {0x30, 0x31, 0x30, 0x31, 0x30, 0x31, 0x39, 0x39, 0x31, 0x32, 0x33, 0x31};
        for (const auto& buffer : Buffer) {
            UID[8] = 0x30 + buffer.Line;
            std::copy_n(UID, 9, std::back_inserter(ledBuffer));                          // 素材UID：行号
            ledBuffer.push_back(0x2C);                                                   // 分隔符：逗号
            ledBuffer.push_back(buffer.Specially);                                       // 移动方式：特效
            ledBuffer.push_back(0x03);                                                   // 移动速度
            ledBuffer.push_back(0x00);                                                   // 停留时间

            std::copy_n(Starting_and_ending_time, 12, std::back_inserter(ledBuffer));    // 播放起始时间与结束时间
            std::copy_n(Material_length, 4, std::back_inserter(ledBuffer));              // 素材属性长度
            ledBuffer.push_back(0x55);                                                   // 标志字节
            ledBuffer.push_back(0xAA);
            ledBuffer.push_back(0x00);                                                   // 保留字节1
            ledBuffer.push_back(0x00);                                                   // 文字旋转：0x00-不旋转 0x01-单字旋转 0x02-区域旋转

            ledBuffer.push_back(0x37);                                                   // 内容属性：默认内码显示
            ledBuffer.push_back(0x32);                                                   // 31：掉电保存  32：掉电不保存
            ledBuffer.push_back(0x33);                                                   // 31：所有素材立即更新 32:本素材立即更新 33：本素材稍后更新

            ledBuffer.push_back(0x31);                                                   // 文本起始标志
            ledBuffer.push_back(0x33);                                                   // 显示屏颜色单、双、三基色(31~33)
            ledBuffer.push_back(0x31);                                                   // 图片编码方式
            ledBuffer.push_back(0x00);                                                   // 保留字节 2
            ledBuffer.push_back(0x00);

            ledBuffer.push_back(0x10);                                                   // 内码区域宽度大小：所在区域宽度 / 8 ,低字节在前，高字节在后
            ledBuffer.push_back(0x00);
            ledBuffer.push_back(0x20);                                                   // 内码文字区域高度：实际大小，低字节在前，高字节在后
            ledBuffer.push_back(0x00);

            ledBuffer.push_back(buffer.Colour);                                          // 字符颜色：0x01-红 0x02-绿 0x03-黄 0x04-蓝 0x05-青 0x06-紫 0x07-白

            ledBuffer.push_back(0x10 | buffer.Font);                                     // 高4位字体：0x00-自定义 0x01-宋体 0x02-楷体 0x03-黑体 0x04-隶书 0x05-行书
                                                                                         // 低4位字号：0x00-12号 0x01-16号 0x02-24号 0x03-32号 0x04-48号 0x05-64号 0x06-80号 0x07-96号

            ledBuffer.push_back(0x00);                                                   // 保留字节3

            for (int i = 0; i < 4; i++) {
                ledBuffer.push_back(((buffer.pBufferLen + 10) >>  (8 * i)) & 0xFF);      // 素材显示内容长度
            }

            std::copy_n(buffer.pBuffer, buffer.pBufferLen, std::back_inserter(ledBuffer));   // 具体显示内容

            ledBuffer.push_back(0xFF);                                                   // 传送过程控制码1, 固定值取0xFF 0x00
            ledBuffer.push_back(0x00);

            ledBuffer.push_back(SEQ++);                                                  // 传送过程控制码2, 该素材在整个报文传送中素材的序号，序号从01开始；低位字节在前，高位字节在后
            ledBuffer.push_back(0x00);

            ledBuffer.push_back(0x01);                                                   // 传送过程控制码3, 固定值取0x01 0x00 0x01 0x00
            ledBuffer.push_back(0x00);
            ledBuffer.push_back(0x01);
            ledBuffer.push_back(0x00);

            ledBuffer.push_back(0x00);                                                   // 保留字节
            ledBuffer.push_back(0x00);
        }
        DisplaySpecially(ledBuffer);
    }else {
        /* 实时显示 */
        for (const auto& buffer : Buffer) {
            ledBuffer.push_back(buffer.Line);                       // 种类编号：行号
            ledBuffer.push_back(0x00);                              // 闪烁标志：默认不闪烁
            ledBuffer.push_back((buffer.Colour << 4) | 0x01);       // 高4位字体颜色，低4位后缀单位颜色
            ledBuffer.push_back(buffer.Font | 0x10);                // 高4位字体，低4位字号
            ledBuffer.push_back(buffer.pBufferLen);                 // 显示内容长度
            std::copy_n(buffer.pBuffer, buffer.pBufferLen, std::back_inserter(ledBuffer));   // 具体显示内容
        }
        DisplayFast(ledBuffer);
    }
    return comm->GetStatus();
}

bool QYLED::DisplayClear(int Line)
{
    std::vector <showBuffer> Buffer;
    struct showBuffer ledBuffer;

    for (int i = 1; i < 7; i++) {
        if (Line != 0) {
            ledBuffer.Line = Line;
        }else {
            ledBuffer.Line = i;
        }
		if (i == 6) {
			ledBuffer.Font = 0x03;
		}else {
			ledBuffer.Font = 0x02;
		}
        ledBuffer.Colour = 0x01;
        ledBuffer.Specially = 0x09;
        ledBuffer.pBufferLen = 2;
        memcpy(ledBuffer.pBuffer, "  ", 2);
        Buffer.push_back(ledBuffer);
        if (Line != 0) {
            break;
        }
    }

    DisplyShow(Buffer);
    return comm->GetStatus();
}

bool QYLED::DisplayExit(void)
{
    DisplayThread_exit.store(true);
    if (myThread.joinable()) {
        myThread.join();
    }

    if (comm != NULL) {
        delete comm;
    }

    comm = NULL;
    return true;
}

bool QYLED::VoicePlay(int Mode, unsigned char *Data, int Data_Len)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    for (int i = 0; i < 4; i++) {
        node.ledBuffer.push_back(((Data_Len + 26) >>  (8 * i)) & 0xFF);   // 数据包总长度
    }

    node.ledBuffer.push_back(0x68);     // 消息类型：语音播报
    node.ledBuffer.push_back(0x02);     // 转发端口：固定COM2

    node.ledBuffer.push_back(0x77);     // 发送ID, 默认ID：0x00 0x00 0x00
    node.ledBuffer.push_back(0x77);
    node.ledBuffer.push_back(0x77);

    for (int i = 0; i < 4; i++) {
        node.ledBuffer.push_back(((Data_Len + 7) >>  (8 * i)) & 0xFF);   // 具体指令长度
    }

    node.ledBuffer.push_back(0xFD);      // 帧头：固定0xFD
    node.ledBuffer.push_back(((Data_Len + 2) >> 8) & 0xFF);      // 语音播放命令字到语音文本内容的字节长度；低位字节在前，高位字节在前
    node.ledBuffer.push_back(((Data_Len + 2) >> 0) & 0xFF);

    node.ledBuffer.push_back(0x01);      // 开始语音合成
    node.ledBuffer.push_back(Mode);      // 编码格式：0x00-GB2312 0x01-GBK 0x02-BIG5 0x03-UTF8

    std::copy_n(Data, Data_Len, std::back_inserter(node.ledBuffer));   // 语音播报内容

    node.ledBuffer.push_back(0x00);      // 保留字节
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 150;
    node.ShowMode = 0x07;

    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();

    return comm->GetStatus();
}

bool QYLED::TrafficLed(int Line, int Mode)
{
    if(comm == NULL){
        log_message(WARN, "费显设备未进行初始化");
        return false;
    }
    struct QYLED_List node;
    node.ledBuffer.clear();

    node.ledBuffer.push_back(0xFE);     // 添加报文头
    node.ledBuffer.push_back(0x5C);
    node.ledBuffer.push_back(0x4B);
    node.ledBuffer.push_back(0x89);

    node.ledBuffer.push_back(0x20);     // 数据包总长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0x67);     // 消息类型：图片素材点播

    node.ledBuffer.push_back(0x88);     // 发送ID, 默认ID：0x00 0x00 0x00
    node.ledBuffer.push_back(0x88);
    node.ledBuffer.push_back(0x88);
    node.ledBuffer.push_back(0x88);

    node.ledBuffer.push_back(0x0D);     // 具体指令长度
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0x01);     // 需要点播的区域个数
    node.ledBuffer.push_back(0xFE);     // 前一项的反码

    node.ledBuffer.push_back(0x00);     // 更新时间：0-立即更新 1-稍后更新

    node.ledBuffer.push_back(0x00);     // 保留字
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(Line);     // 区域号

    node.ledBuffer.push_back(Mode);     // 图片起始序号：0 - 255
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0x01);     // 点播素材数量，低位在前
    node.ledBuffer.push_back(0x00);

    node.ledBuffer.push_back(0x00);     // 显示方式：0x00-跟随显示模板
    node.ledBuffer.push_back(0x00);     // 显示速度：0x00-跟随显示模板  0~7
    node.ledBuffer.push_back(0x00);     // 停留时间：0x00-跟随显示模板

    node.ledBuffer.push_back(0xFF);     // 填充报文尾部
    node.ledBuffer.push_back(0xFF);

    node.timeOut = 150;
    node.ShowMode = 0x08;

    mtx.lock();
    ledList.push_back(node);
    mtx.unlock();

    return comm->GetStatus();
}
void DisplayThread(class QYLED *myThread)
{
    log_message(INFO, "创建异步处理显示屏控制指令线程成功");
    while (!myThread->DisplayThread_exit.load()) {
        if (myThread->ledList.size() == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }
        myThread->LedRelay = false;
        auto it = myThread->ledList.begin();
        myThread->comm->Write(it->ledBuffer.data(), it->ledBuffer.size());
        hex_message(INFO, "写费显", it->ledBuffer.data(), it->ledBuffer.size());
        if(myThread->DisplayReply(it->ShowMode, it->timeOut) == false){
			myThread->comm->Write(it->ledBuffer.data(), it->ledBuffer.size());
			hex_message(INFO, "重写费显", it->ledBuffer.data(), it->ledBuffer.size());
			myThread->DisplayReply(it->ShowMode, it->timeOut);
		}

        myThread->mtx.lock();
        myThread->ledList.erase(it);     // 删除首节点
        myThread->mtx.unlock();
    }

    log_message(INFO, "退出异步处理显示屏控制指令线程成功");
}

bool QYLED::CommunicationAnalysis(unsigned char *Cmd, int CmdLen)
{
    if((Cmd[9] == 0x92) && (Cmd[10] == 0x79) && (Cmd[11] == 0x95) && (Cmd[12] == 0x72)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x01) LedRelay = true;
            hex_message(TRACE, "LED屏切换显示页正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏切换显示页错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏切换显示页重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏切换显示页未知响应", Cmd, CmdLen);
        }
    }else if((Cmd[9] == 0x22) && (Cmd[10] == 0x22) && (Cmd[11] == 0x22) && (Cmd[12] == 0x22)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x02) LedRelay = true;
            hex_message(TRACE, "LED屏继电器控制正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏继电器控制错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏继电器控制重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏继电器控制未知响应", Cmd, CmdLen);
        }
    }else if((Cmd[9] == 0x33) && (Cmd[10] == 0x33) && (Cmd[11] == 0x33) && (Cmd[12] == 0x33)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x03) LedRelay = true;
            hex_message(TRACE, "LED屏息屏控制正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏息屏控制错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏息屏控制重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏息屏控制未知响应", Cmd, CmdLen);
        }
    }else if((Cmd[9] == 0x44) && (Cmd[10] == 0x44) && (Cmd[11] == 0x44) && (Cmd[12] == 0x44)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x04) LedRelay = true;
            hex_message(TRACE, "LED屏亮度控制正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏亮度控制错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏亮度控制重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏亮度控制未知响应", Cmd, CmdLen);
        }
    }else if((Cmd[9] == 0x55) && (Cmd[10] == 0x55) && (Cmd[11] == 0x55) && (Cmd[12] == 0x55)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x05) LedRelay = true;
            hex_message(TRACE, "LED屏实时采集正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏实时采集错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏实时采集重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏实时采集未知响应", Cmd, CmdLen);
        }
    }else if((Cmd[9] == 0x66) && (Cmd[10] == 0x66) && (Cmd[11] == 0x66) && (Cmd[12] == 0x66)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x06) LedRelay = true;
            hex_message(TRACE, "LED屏内码显示正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏内码显示错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏内码显示重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏内码显示未知响应", Cmd, CmdLen);
        }
    }else if((Cmd[9] == 0x77) && (Cmd[10] == 0x77) && (Cmd[11] == 0x77)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x07) LedRelay = true;
            hex_message(TRACE, "LED屏语音播报正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏语音播报错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏语音播报重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏语音播报未知响应", Cmd, CmdLen);
        }
    }else if((Cmd[9] == 0x88) && (Cmd[10] == 0x88) && (Cmd[11] == 0x88) && (Cmd[12] == 0x88)){
        if(Cmd[17] == 0x31){
            if (nMode == 0x08) LedRelay = true;
            hex_message(TRACE, "LED屏图片点播正确响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x32){
            hex_message(WARN, "LED屏图片点播错误响应", Cmd, CmdLen);
        }else if(Cmd[17] == 0x33){
            hex_message(WARN, "LED屏图片点播重传响应", Cmd, CmdLen);
        }else{
            hex_message(WARN, "LED屏图片点播未知响应", Cmd, CmdLen);
        }
    }else{
        hex_message(TRACE, "LED屏未知响应响应", Cmd, CmdLen);
    }
	return true;
}
void DisplayReplyThread(class QYLED *myLed)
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
		/**将获取到的数据进行保存**/
		memcpy(Recv_Data + pos, Recv_Data_Min, ret);
		pos += ret;
        if(pos < 10) {
            continue;
        }
Find_Frame:
		for(i = Index2; i < pos - 3; i++){
			/**找到数据头**/
			if((Recv_Data[i] == 0xFE) && (Recv_Data[i + 1] == 0x5C) &&
                (Recv_Data[i + 2] == 0x4B) && (Recv_Data[i + 3] == 0x89)){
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
            Command_Len = Recv_Data[Index1 + 4] << 0 | Recv_Data[Index1 + 5] << 8 | Recv_Data[Index1 + 6] << 16 | Recv_Data[Index1 + 7] << 24;
        }

        if(Command_Len > (pos - Index1)){
            /**数据帧不完整**/
            continue;
        }else if(Command_Len < (pos - Index1)){
            /**大于一帧数据**/
            Frame_Data_Len = Command_Len;
            Index2 = Index1 + Frame_Data_Len;
        }else{
            /**刚好一帧数据**/
            Index2 = 0;
            Frame_Data_Len = Command_Len;
        }

        myLed->CommunicationAnalysis(&Recv_Data[Index1], Frame_Data_Len);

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

		if(pos < 10){
			/**不够完整的帧**/
			continue;
		}
		goto Find_Frame;
	}
}
