#include "netMsgServerAgent.h"

#include "../rapidjson/document.h"
#include "../rapidjson/writer.h"
#include "../rapidjson/stringbuffer.h"
#include <sys/time.h>


extern struct deviceNode ioNode[MAX_NUM_DEVIDE];

netMsgServerAgent::netMsgServerAgent(BiDirectionalQueueManager<std::string>& mq) : 
    reportPort(-1), comQue(mq),
    udpSock(INVALID_SOCKET)
{
}

netMsgServerAgent::~netMsgServerAgent()
{
}

int netMsgServerAgent::serverInit(const char* ip, int port)
{
    if (udpSock == INVALID_SOCKET)
    {       
        udpSock = netUdp::createNew(ip,port,this);
        if (udpSock == INVALID_SOCKET)
        {
            ERR_PRT("com net init error ip %s,port %d\n", ip, port);
            return -1;
        }
    }

    if (thrTranSRecv.get() == nullptr)
    {
        thrTranSRecv.reset(new ThreadHelper(std::bind(&netMsgServerAgent::sendDataToNet, this)));
    }
    
    return 0;
}

int netMsgServerAgent::serverClose()
{
    if (udpSock > 0)
    {
        netUdp::netclose(udpSock);
        udpSock = INVALID_SOCKET;
    }

    return 0;
}

int netMsgServerAgent::protocalParse(int fd, const char *data, int length, std::string &,struct sockaddr_in remote)
{
    if(data == nullptr || length <= 0){
        return -1;
    }

    

    std::string msg(data, length);
    printf("recv msg to %d\n",data[0]);

    int devID = data[0];
    for(int i(0);i<MAX_NUM_DEVIDE;i++){
        //INFO_PRT("ioNode[i].nodeIndex %d\n",ioNode[i].nodeIndex);
        if (devID == ioNode[i].nodeIndex)
        {
            struct timeval tv;
            gettimeofday(&tv, NULL);
            INFO_PRT("send data to dev %d,time %ld,length %d\n", devID, tv.tv_sec * 1000 * 1000 + tv.tv_usec,length - 3);
            ioNode[i].ioWrite(&ioNode[i], data + 3, length - 3);
            break;
        }
    }

    // if (comQue.try_enqueue_sendQ(msg) == false)
    // {
    //     ERR_PRT("error try_enqueue_sendQ msg ,is full\n");
    // }

    std::string reqIP = inet_ntoa(remote.sin_addr);
    if(reqIP == HOST_MACHINE_DETECT_IP || reqIP == HOST_MACHINE_TRACK_IP ){
        return 0;
    }

    reportIP = reqIP;
    reportPort = ntohs(remote.sin_port);

    return 0;
}


int netMsgServerAgent::sendDataToNet()
{

    std::string data;
    while(comQue.wait_dequeue_timed_recvQ(data, std::chrono::milliseconds(500)) == true)
    {
    
        if (udpSock != INVALID_SOCKET && (reportIP.empty() == false))
        {
            int sendLen = netUdp::netUdpSend(udpSock,data.c_str(), data.size(), reportIP.c_str(), reportPort);
            //INFO_PRT("send data to udp net length %d\n",sendLen);
        }
    }

    return 0;
}

/***************************************************************************/

netCmdServer::netCmdServer():
    udpFD(-1)
{
    jsonCall.insert(std::make_pair("mirrorCorrect", std::bind(&netCmdServer::callMirrorCorrect, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("startTrackTarget", std::bind(&netCmdServer::callStartTrack, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("stopTrackTarget", std::bind(&netCmdServer::callStopTrack, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("setReportAddr", std::bind(&netCmdServer::callSetReportAddr, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("setWorkmode", std::bind(&netCmdServer::callSetWorkMode, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("openComDev", std::bind(&netCmdServer::callOpenSerialCom, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("closeComDev", std::bind(&netCmdServer::callCloseSerialCom, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("startLockTarget", std::bind(&netCmdServer::callTargetLock, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("stopLockTarget", std::bind(&netCmdServer::callTargetunLock, this, std::placeholders::_1)));
}

netCmdServer::~netCmdServer()
{
}

int netCmdServer::serverInit(const char *ip, int port)
{
    if (udpFD < 0)
    {
        udpFD = netUdp::createNew(ip, port,this);
        if (udpFD < 0)
        {
            ERR_PRT("com net init error ip %s,port %d\n", ip, port);
            return -1;
        }
    }

    INFO_PRT("\n");

    if (netCom.get() == nullptr)
    {
        netCom.reset(new netMsgServerAgent(comQue));
        if (netCom->serverInit(ip, port) < 0)
        {
            ERR_PRT("error netSerialServer serverInit\n");
        }
    }
    INFO_PRT("\n");

    if (devCom.get() == nullptr)
    {
        devCom.reset(new netMsgServer(comQue));
        if (devCom->devNodeInit() < 0)
        {
            ERR_PRT("error serialServer init\n");
        }
    }
    INFO_PRT("\n");
    return 0;
}

int netCmdServer::serialClose()
{
    return 0;
}

int netCmdServer::protocalParse(int fd, const char *data, int length, std::string &repStr)
{
    if (length <= 0)
    {
        return -1;
    }

    INFO_PRT("recv json %s\n",data);
    rapidjson::Document jsonDoc;
    jsonDoc.Parse(data);
    // 检查解析是否成功且 "param" 字段存在且为对象类型
    if (jsonDoc.HasParseError() || jsonDoc.IsObject() == false || 
            jsonDoc.HasMember("param") ==false|| jsonDoc["param"].IsObject()  == false)
    {
        ERR_PRT("error json foramt %s\n", data);
        return -1;
    }

    const char *cmd = jsonDoc.HasMember("cmd") ? jsonDoc["cmd"].GetString() : nullptr;
    if (cmd == nullptr)
    {
        ERR_PRT("error cmd param\n");
        return -1;
    }

    int id = jsonDoc.HasMember("id") ? jsonDoc["id"].GetInt() : 0;

    //const rapidjson::Value& param =  jsonDoc["param"];
    auto iter = jsonCall.find(cmd);
    if (iter == jsonCall.end())
    {
        ERR_PRT("error no such cmd\n");
        return -1;
    }

    rapidjson::Document repJson;
    repJson.SetObject();

    repJson.AddMember("cmd", rapidjson::StringRef(cmd), repJson.GetAllocator());
    repJson.AddMember("id", id, repJson.GetAllocator());

    (iter->second(jsonDoc["param"]) == 0) ? repJson.AddMember("result", "success", repJson.GetAllocator()) : repJson.AddMember("result", "fail", repJson.GetAllocator());

    rapidjson::Value extParam(rapidjson::Type::kObjectType);
    repJson.AddMember("extParam", extParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    repStr = buffer.GetString();
    INFO_PRT("repStr json %s\n",repStr.data());

    return 0;
}

int netCmdServer::callSetReportAddr(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("ip") && reqJson.HasMember("port"))
    {
        // INFO_PRT("ip %s ,port %d\n", reqJson["ip"].GetString(), reqJson["port"].GetInt());

        // netCom->setReportAddr(reqJson["ip"].GetString(), reqJson["port"].GetInt());
        return 0;
    }
    INFO_PRT("ip %d,port %d\n",reqJson.HasMember("ip") && reqJson.HasMember("port"));

    return -1;
}

int netCmdServer::callSetWorkMode(const rapidjson::Value &reqJson)
{

    if (reqJson.HasMember("mode"))
    {
    }

    return -1;
}

int netCmdServer::callOpenSerialCom(const rapidjson::Value &reqJson)
{
    serialDevice serDev = {};
    if (reqJson.HasMember("baudRate") && reqJson.HasMember("dataBits") &&
        reqJson.HasMember("stopBit") && reqJson.HasMember("flowCtrl") &&
        reqJson.HasMember("parity") && reqJson.HasMember("devID"))
    {
        
    }

    return -1;
}

int netCmdServer::callCloseSerialCom(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("devID"))
    {
       
    }

    return -1;
}

int netCmdServer::callStartTrack(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("x") && reqJson.HasMember("y") && reqJson.HasMember("w") &&reqJson.HasMember("h"))
    {
       
    }

    return -1;
}

int netCmdServer::callMirrorCorrect(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("coordMap") && reqJson["coordMap"].IsArray())
    {
        
    }

    return -1;
}

int netCmdServer::callTargetLock(const rapidjson::Value &reqJson)
{
    return 0;
}

int netCmdServer::callTargetunLock(const rapidjson::Value &reqJson)
{
    return 0;
}

int netCmdServer::callStopTrack(const rapidjson::Value &reqJson)
{
    return 0;
}
