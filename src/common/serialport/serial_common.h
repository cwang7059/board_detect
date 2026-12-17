/*
*   串口通信封装
*/
#ifndef __SERIAL_COMMON_H__
#define __SERIAL_COMMON_H__
#include "uart.h"
#include "mlog4cplus.h"
#include "netTool.h"

//串口默认配置
#define BUAD_RATE   115200
#define FLOW_CTRL   0
#define DATA_BITS   8
#define STOP_BITS   1



#define PARITY      'N'

class serialTool{
public:
    static int serialToolInit(cmdParser* parser,std::string devName,
                        int speed = BUAD_RATE,int flow_ctrl = FLOW_CTRL,int databits = DATA_BITS,int stopbits = STOP_BITS,int parity = PARITY);

    static int serialSend(int serialFD,const char* data,int length);

    static int serialClose(int serialFD);

};




#endif