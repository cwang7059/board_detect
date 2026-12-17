#ifndef _NETSERIALSERVER_H_
#define _NETSERIALSERVER_H_

#include "asyncBase.h"
#include "netBase.h"
#include "netComm.h"
#include "nodeDevice.h"
#include "nodeCommonDef.h"

#include <queue>
#include <mutex>
#include <map>

#include "../rapidjson/document.h"
#include "../rapidjson/writer.h"
#include "../rapidjson/stringbuffer.h"

#define HOST_MACHINE_DETECT_IP      "192.168.1.173"
#define HOST_MACHINE_TRACK_IP       "192.168.1.172"

#define HOST_MACHINE_SERVER_PORT    18901


// 接收上位机发送的串口数据
class netMsgServerAgent:public cmdParser{
public:
    netMsgServerAgent(BiDirectionalQueueManager<std::string>& mq);
    virtual ~netMsgServerAgent();

    int serverInit(const char* ip,int port);
    int serverClose();

//    void setReportAddr(std::string ip,int port){ reportIP = ip; reportPort = port;}

    // 接收通过udp发送来的串口数据
    
    virtual int protocalParse(int fd,const char* ,int ,std::string&,struct sockaddr_in) override;

protected:
    int sendDataToNet(); 

private:
    std::string                         reportIP;
    int                                 reportPort;

    int                                 udpSock;
    std::unique_ptr<netUdp>             udpCom;
    std::unique_ptr<ThreadHelper>       thrTranSRecv;
    BiDirectionalQueueManager<std::string>& comQue;
};



// 接收上位机控制指令
class netCmdServer:public cmdParser{ 
public:
    netCmdServer();
    virtual ~netCmdServer();

    int serverInit(const char *ip,int port);
    int serialClose();

    

    // 接收通过udp发送来的串口数据
    virtual int protocalParse(int fd,const char* ,int ,std::string& repStr) override;
 

protected:
    int callSetReportAddr(const rapidjson::Value& reqJson);
    int callSetWorkMode(const rapidjson::Value& reqJson);
    int callOpenSerialCom(const rapidjson::Value& reqJson);
    int callCloseSerialCom(const rapidjson::Value& reqJson);
    int callStartTrack(const rapidjson::Value& reqJson);
    int callStopTrack(const rapidjson::Value& reqJson);
    int callMirrorCorrect(const rapidjson::Value& reqJson);
    int callTargetLock(const rapidjson::Value& reqJson);
    int callTargetunLock(const rapidjson::Value& reqJson);
private:
    int                                     udpFD;
    std::unique_ptr<netUdp>                 cmdUdp;
    std::unique_ptr<netMsgServerAgent>        netCom;
    std::unique_ptr<netMsgServer>           devCom;

    BiDirectionalQueueManager<std::string> comQue;

    typedef std::function<int(rapidjson::Value&)> cmdCall;
    std::map<std::string,cmdCall>       jsonCall;
};

#endif