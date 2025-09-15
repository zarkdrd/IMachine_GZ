/*************************************************************************
    > File Name: src/main.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-30
 ************************************************************************/
#include <iostream>
#include "Signal.h"
#include "IMachine.h"
#include "LEDBoard.h"
#include "CommManage.h"
#include "Log_Message.h"
#include "Auto_version.h"
#include "Get_Inifiles.h"

int main(void)
{
	IniFile::getInstance()->Load("Config.ini");
	create_signal_capture();
	log_message(INFO, "==== Soft version:%s  Compile Time: %s ====", VERSION, COMPILEDATE);

	class IMachine *myIMachine = new IMachine();

	if(myIMachine->Init() == false){
		delete myIMachine;
		exit_program();
	}

	myIMachine->Start();

	sleep(2);

	return 0;
}
