#include "netMsgServerAgent.h"
#include "mlog4cplus.h"
#include "../rapidjson/document.h"
#include "sysRunCfg.h"


#include <sys/ioctl.h>
#include <linux/serial.h>
#include <functional>
#include <sys/time.h>




static struct serialDevice comDev[MAX_NUM_COM_DEVIDE] = {
    {
        "/dev/ttyAMA1",115200,1,'N',0,8,0
    },
    {
        "/dev/ttyAMA2",115200,1,'N',0,8,0
    }
};


static struct netDevice netDev[MAX_NUM_NET_DEVIDE] = {
    {"0.0.0.0",16518,"192.168.1.173",17101},
    {"0.0.0.0",16519,"0.0.0.0",17100},
    {"0.0.0.0",16520,"192.168.1.173",17100},
    {"0.0.0.0",16517,"0.0.0.0",17101},
};


struct deviceNode ioNode[MAX_NUM_DEVIDE] = {
    {-1, 0,{.serInfo = &comDev[0]}, ioSerialWrite, ioSerialClose, ioSerialInit},    // 预留与粗跟板通信串口
    {-1, 1,{.serInfo = &comDev[1]}, ioSerialWrite, ioSerialClose, ioSerialInit},    // 预留与精跟相机通信串口
    {-1, 2,{.netInfo = &netDev[0]}, ioInetWrite, ioInetClose, ioInetInit},          // 与转台通信
    {-1, 3,{.netInfo = &netDev[3]}, ioInetWrite, ioInetClose, ioInetInit},          // 与摆镜通信
    {-1, 10,{.netInfo = &netDev[1]}, ioInetWrite, ioInetClose, ioInetInit},         // 精跟通信
    {-1, 11,{.netInfo = &netDev[2]}, ioInetWrite, ioInetClose, ioInetInit}          // 粗跟通信
};

netMsgServer::netMsgServer(BiDirectionalQueueManager<std::string>& mq):
    quitFlag(false),comQue(mq)
{
	DevSysRunCfg sysRunCfg;

    jsonConfTool<DevSysRunCfg>          onvifCfgTool(onvifDevCfgName);
    memset(&sysRunCfg, 0, sizeof(sysRunCfg));

    jsonConfTool<DevSysRunCfg>::DefaultCfg defaultCfgFun = genDefaultDevCfg;
    jsonConfTool<DevSysRunCfg>::DeserializeJson fromJsonOnvif = onvifCfgFromJson;

    onvifCfgTool.loadCfg(sysRunCfg, fromJsonOnvif, defaultCfgFun);

	for (int i (0); i < MAX_NUM_NET_DEVIDE; i++) {
		if ((i%2) == 0) {
			strcpy(netDev[i].remoteIP, sysRunCfg.detectBoardIP);
		}
	}
}

netMsgServer::~netMsgServer()
{
    for(int i(0);i<MAX_NUM_DEVIDE;i++){
        if(ioNode[i].nodeFd > 0){
            ioNode[i].ioClose(&ioNode[i]);
        }
    }
}


int netMsgServer::protocalParse(int fd ,const char *data, int length, std::string &)
{
    if(length <= 0 || data == nullptr){
        ERR_PRT("serial fd error read data\n");
        return -1;
    }

    int comID = -1;
    for(int i(0);i<MAX_NUM_DEVIDE;i++){
        if(ioNode[i].nodeFd == fd){
            comID = ioNode[i].nodeIndex;
            break;
        }
    }

    if(comID < 0)   
        return -1;

    uint8_t comData[5120] = {};
    comData[0] = comID&0xFF;
    comData[1] = (length >> 8) & 0xFF;
    comData[2] = length & 0xFF;
    memcpy(comData+3,data,length);

    std::string msg((char*)comData,length + 3);
    if(comQue.try_enqueue_recvQ(msg) == false){
        ERR_PRT("try_enqueue_recvQ \n");
    }
    
    
    return 0;
}

int netMsgServer::devNodeInit()
{
    for (int i(0); i < MAX_NUM_DEVIDE; i++)
    {
        if (ioNode[i].nodeFd > 0)
        {
            ioNode[i].ioClose(&ioNode[i]);
            ioNode[i].nodeFd = -1;
        }

        if(ioNode[i].ioInit(&ioNode[i],this) <= 0){
            ERR_PRT("error open dev index %d\n",ioNode[i].nodeIndex);
        }
    }

    //thrTransSend.reset(new ThreadHelper(std::bind(&netMsgServer::dataRouter,this)));
  
    return 0;
}


int netMsgServer::dataRouter()
{
    std::string comStr;

    bool isSucc = comQue.wait_dequeue_timed_sendQ(comStr,std::chrono::milliseconds(500));
    if(isSucc == true){
        int comID = comStr.data()[0];
        struct timeval tv;
        gettimeofday(&tv,NULL);
        INFO_PRT("send data to dev %d,time %ld\n",comID,tv.tv_sec*1000*1000+tv.tv_usec);
        int length = ((comStr.data()[1]) << 8) + comStr.data()[2];

        for(int i(0);i<MAX_NUM_DEVIDE;i++){
            if(comID == ioNode[i].nodeIndex){
                ioNode[i].ioWrite(&ioNode[i],comStr.data() + 3,length);
            }
        }
    }

    return 0;
}

