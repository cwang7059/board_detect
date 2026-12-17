#include <chrono>

#include "mlog4cplus.h"
#include "netTool.h"
#include "serial_common.h"
#include "uart.h"

int serialTool::serialToolInit(cmdParser* parser,std::string devName, int speed, int flow_ctrl, int databits, int stopbits, int parity)
{
    
    int serialFD = HI_Serial_Open(devName.c_str());
    if (serialFD < 0)
    {
        ERR_PRT("error HI_Serial_Open %s\n", devName.c_str());
        return -1;
    }

    if (HI_Serial_Set(serialFD, speed, flow_ctrl, databits, stopbits, parity) < 0)
    {
        HI_Serial_Close(serialFD);
        ERR_PRT("error HI_Serial_Set %s\n", devName.c_str());
        return -1;
    }

   
    // add serial fd to selectHelper
    SelectHelperV2::INS().FD_SELECT(serialFD,parser);

    return serialFD;
}

int serialTool::serialSend(int fd,const char *data, int length)
{
   
    if(fd > 0 && data  != nullptr){
        return HI_Serial_Send(fd,data,length);
    }
    return -1;
}

int serialTool::serialClose(int serialFD)
{
    if(serialFD > 0){
        SelectHelperV2::INS().FD_CANCEL(serialFD);
        HI_Serial_Close(serialFD);
        serialFD = -1;
    }

    return 0;
}
