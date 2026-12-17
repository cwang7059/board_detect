#include "msgServer.h"
#include "mlog4cplus.h"
#include "nodeCommonDef.h"
#include "capture_comm.h"
#include "capture_init.h"

#include "hi_comm_vpss.h"
#include "mpi_vpss.h"
#include <limits>
#include <time.h>

#include "../rapidjson/document.h"
#include "../rapidjson/writer.h"
#include "../rapidjson/stringbuffer.h"

#define MAX_NUM_COM_DEVIDE 1
#define MAX_NUM_NET_DEVIDE 2
#define MAX_NUM_DEVIDE (MAX_NUM_COM_DEVIDE + MAX_NUM_NET_DEVIDE)

#define IP_TRACK_BOARD "192.168.1.172"
#define PORT_TRACK_BOARD 17100
#define IP_NET_AGENT "192.168.1.172"
#define PORT_NET_AGENT 16520
#define PORT_TURNTABLE_AGENT 16518

extern DevSysRunCfg  sysRunCfg;

// 由于通讯延迟问题，进行电气修改。粗跟直接与转台相连
// 增加一路串口与网口。串口用于与转台通信，网口用于接收透传程序发送控制转台指令及转台消息上报至上位机
static struct serialDevice comDev[MAX_NUM_COM_DEVIDE] = {
    {
        "/dev/ttyAMA3", 921600, 1, 'N', 0, 8, 0 // 24/07/24, 由于转台伺服指令存在不定时延时问题，电气修改。伺服指令由粗跟板直接发送
    }};

// 发送数据封装为固定ip port
static struct netDevice netDev[MAX_NUM_NET_DEVIDE] = {
    {"0.0.0.0", 17101, IP_NET_AGENT, PORT_TURNTABLE_AGENT}, // 透传转台消息。上位机控制及状态上报
    {"0.0.0.0", 17100, IP_NET_AGENT, PORT_NET_AGENT},       // 网络通讯，用于接口开始搜索与停止搜索指令
};

static struct deviceNode ioNode[MAX_NUM_DEVIDE] = {
    {-1, 2, {.netInfo = &netDev[0]}, ioInetWrite, ioInetClose, ioInetInit},       // netDev[0] 透传转台消息。上位机控制及状态上报
    {-1, 3, {.serInfo = &comDev[0]}, ioSerialWrite, ioSerialClose, ioSerialInit}, // 与转台通信的串口
    {-1, 11, {.netInfo = &netDev[1]}, ioInetWrite, ioInetClose, ioInetInit}       // 粗跟程序控制通道
};

netMsgServer::netMsgServer() : 
    algorStat(ALG_NO_RUN_STATE), devCfgTool(sysDevCfgName),onvifCfgTool(onvifDevCfgName),Az(0),Ei(0),workMode(WORK_MANUAL_SEARCH_MODE),
    searchTimer(std::bind(&netMsgServer::checkGuideTarget,this,std::placeholders::_1),&searchTimer),
    isGuideSerach(false),isScaning(false),AzSave(0) ,EiSave(0)
{
    memset(&m_objDetect, 0, sizeof(m_objDetect));

    jsonCall.insert(std::make_pair("startDetect", std::bind(&netMsgServer::callStartDetect, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("stopDetect", std::bind(&netMsgServer::callStopDetect, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("roiDetect", std::bind(&netMsgServer::callRoiDetect, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("setTurnTableParam", std::bind(&netMsgServer::callSetTurnTableParam, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("startAutoDetect", std::bind(&netMsgServer::callStartAutoDetect, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("stopAutoDetect", std::bind(&netMsgServer::callStopAutoDetect, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("targetGuidance", std::bind(&netMsgServer::callTargetGuidance, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("ignoreTarget", std::bind(&netMsgServer::callIngnoreTarget, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("setSystime", std::bind(&netMsgServer::callSetSystime, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("turntableTrackLimit", std::bind(&netMsgServer::callTurntableTrackLimit, this, std::placeholders::_1)));
	jsonCall.insert(std::make_pair("videoRecord", std::bind(&netMsgServer::callVideoRecord, this, std::placeholders::_1)));
	jsonCall.insert(std::make_pair("videoRecordState", std::bind(&netMsgServer::callVideoRecordStatus, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("setLaserStat", std::bind(&netMsgServer::callSetLasetStat, this, std::placeholders::_1)));


    memset(&sysRunCfg, 0, sizeof(sysRunCfg));

    jsonConfTool<DevSysRunCfg>::DeserializeJson fromJson = devCfgFromJson;
    jsonConfTool<DevSysRunCfg>::DeserializeJson toJson = devCfgToJson;
    jsonConfTool<DevSysRunCfg>::DefaultCfg defaultCfgFun = genDefaultDevCfg;
    jsonConfTool<DevSysRunCfg>::DeserializeJson fromJsonOnvif = onvifCfgFromJson;

    devCfgTool.loadCfg(sysRunCfg, fromJson, defaultCfgFun);
    onvifCfgTool.loadCfg(sysRunCfg, fromJsonOnvif, defaultCfgFun);

    devCfgTool.saveCfg(sysRunCfg, toJson);


    for(int i(0);i<MAX_NUM_NET_DEVIDE;i++){
        strcpy(netDev[i].remoteIP,sysRunCfg.trackBoardIP);
    }

    for(int i(0);i<MAX_NUM_NET_DEVIDE;i++){
        INFO_PRT("trackboard ip %s\n",sysRunCfg.trackBoardIP);
    }

    sysRunCfg.trackPanLeftLimit = TURNTABLE_LEFT_THRESHOLD;
    sysRunCfg.trackPanRightLimit = TURNTABLE_RIGHT_THRESHOLD;
    sysRunCfg.trackTitleDownLimit = TURNTABLE_DOWN_THRESHOLD;
    sysRunCfg.trackTitleUpLimit = TURNTABLE_UP_THRESHOLD;
}

netMsgServer::~netMsgServer()
{
}

int netMsgServer::cmdParse(const char *data, int length, std::string &repStr)
{
    rapidjson::Document jsonDoc;
    INFO_PRT("recv json %s\n", data);
    jsonDoc.Parse(data);
    // 检查解析是否成功且 "param" 字段存在且为对象类型
    if (jsonDoc.HasParseError() || jsonDoc.IsObject() == false ||
        jsonDoc.HasMember("param") == false || jsonDoc["param"].IsObject() == false)
    {
        // ERR_PRT("error json foramt %s\n", data);
        return -1;
    }

    const char *cmd = jsonDoc.HasMember("cmd") ? jsonDoc["cmd"].GetString() : nullptr;
    if (cmd == nullptr)
    {
        ERR_PRT("error cmd param\n");
        return -1;
    }

    int id = jsonDoc.HasMember("id") ? jsonDoc["id"].GetInt() : 0;

    // const rapidjson::Value& param =  jsonDoc["param"];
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
    INFO_PRT("repStr json %s\n", repStr.data());

    return 0;
}

int netMsgServer::protocalParse(int fd, const char *data, int length, std::string &rep)
{
    if (length <= 0 || data == nullptr)
    {
        ERR_PRT("serial fd error read data\n");
        return 0;
    }

    int devIndex = -1;
    for (int i(0); i < MAX_NUM_DEVIDE; i++)
    {
        if (ioNode[i].nodeFd == fd)
        {
            devIndex = ioNode[i].nodeIndex;
            break;
        }
    }

    if (devIndex == 2)
    { //
        // 上位机发送的控制转台指令，使用串口下发
        ioNode[1].ioWrite(&ioNode[1], data, length);
    }
    else if (devIndex == 3)
    {
        // 转台方位俯仰上报，由网口转发出去
        ioNode[0].ioWrite(&ioNode[0], data, length);
        
        Az = ((short)(data[2] << 8) + data[3])/100.0;
        Ei = ((short)(data[4] << 8) + data[5])/100.0;
        // 发送到算法模块
        float tt[2] = {Az,Ei};
        algor->updateSensorInfo(tt,sizeof(tt));
    }
    else if (devIndex == 11)
    {
        // 上位机发送的控制粗跟程序指令
        cmdParse(data, length, rep);
    }
    else
    {
        ERR_PRT("error unkonw id %d\n", devIndex);
    }

    return 0;
}

int netMsgServer::serverInit()
{

    for (int i(0); i < MAX_NUM_DEVIDE; i++)
    {
        if (ioNode[i].ioInit(&ioNode[i], this) <= 0)
        {
            ERR_PRT("error open dev index %d\n", ioNode[i].nodeIndex);
        }
    }

    algor.reset(new imgAlgorManager(VPSS_GRP_ID_HK, VPSS_GRP_CHN_ALGOR, condVar));
    algor->managerInit();

    thrRecvMsg.reset(new ThreadHelper(std::bind(&netMsgServer::daemon, this),false,{0,1}));
    thrStatusReport.reset(new ThreadHelper(std::bind(&netMsgServer::sysStatusReport, this),false,{0,1}));
    thrAutoGuide.reset(new ThreadHelper(std::bind(&netMsgServer::guideAndSearch, this),false,{0,1}));
    INFO_PRT("netMsgServer init success %p \n", thrStatusReport.get());

	mVideoRecord.reset(new VideoRecord(VI_PIPE_HK, VI_CHN_HK, VENC_H264_FILE_CHN));
    return 0;
}

int netMsgServer::serverClose()
{

    return 0;
}

int netMsgServer::targetTrackAndReport(AlgorObjectArray &objArr)
{
    // 单目标追踪，开始控制转台并发送数据给精跟踪板
    DetectRect rect = objArr.rect[0];

    // 发送控制转台指令
    int offset = 0;
    char turnTableCmd[32] = {};

    // to do 填写转台控制指令,注意offset值的修改
    turnTableCmd[offset++] = 0x8E;
    turnTableCmd[offset++] = 0x1;

    // int eccentricTrack_x = (960 - sysRunCfg.detectOffsetX);
    // int eccentricTrack_y = (sysRunCfg.detectOffsetY - 720);

    int centerPos_x = rect.x + rect.w / 2 - 1920 / 2;
    int centerPos_y = 1440 / 2 - (rect.y + rect.h / 2);

    if (sysRunCfg.trackTitleDownLimit < Ei && sysRunCfg.trackTitleUpLimit > Ei &&
        sysRunCfg.trackPanLeftLimit > Az && sysRunCfg.trackPanRightLimit < Az)
    {
        cmdToTurntable(centerPos_x, centerPos_y);
    }else{
        cmdToTurntable(0, 0, 0x4);
    }

    // 发送目标位置信息到精跟板,用于设定目标初位置。此消息由透传程序转发到精跟板
    rapidjson::Document repJson;
    repJson.SetObject();

    repJson.AddMember("cmd", "targetPos", repJson.GetAllocator());
    repJson.AddMember("id", 0, repJson.GetAllocator());

    rapidjson::Value repParam(rapidjson::Type::kObjectType);
    repParam.AddMember("x", rect.x, repJson.GetAllocator());
    repParam.AddMember("y", rect.y, repJson.GetAllocator());
    repParam.AddMember("w", rect.w, repJson.GetAllocator());
    repParam.AddMember("h", rect.h, repJson.GetAllocator());
    repParam.AddMember("Az", Az, repJson.GetAllocator());
    repParam.AddMember("Ei", Ei, repJson.GetAllocator());

    repJson.AddMember("param", repParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    // 改为直接向精跟程序端口发送目标坐标，不再经过消息透传程序,否则会导致上位机一直收到反馈的json串
    netUdp::netUdpSend(ioNode[2].nodeFd, (const char *)buffer.GetString(), buffer.GetSize(), sysRunCfg.trackBoardIP, PORT_TRACK_BOARD);

    return 0;
}

int netMsgServer::report(AlgorObjectArray &objArr)
{

    // 发现与追踪模式转换判断
    if (objArr.trackMode == ALGOR_TRACKING_MODE)
    {
        algorStat = ALG_TRACKING_STATE;
    }
    else
    {
        algorStat = ALG_RUNNING_SEARCH_STATE;
    }


    // 只搜索 不控制转台
    if (workMode == WORK_MANUAL_SEARCH_MODE)
    {
        //    cmdToTurntable(0, 0, 1, 0);
            cmdToTurntable(0, 0, 0x4);
    }
    else if (workMode == WORK_CILICK_SEARCH_MODE) // 目标点选
    {
        //INFO_PRT("objArr.trackMode %d\n", objArr.trackMode);
        if (algorStat == ALG_TRACKING_STATE && (objArr.nums == 1))
        {
            targetTrackAndReport(objArr);
        }else{
        //    cmdToTurntable(0, 0, 1, 0);
            cmdToTurntable(0, 0, 0x4);
           
        }
    }
    else if (workMode == WORK_GUIDE_SEARCH_MODE || workMode == WORK_AUTO_SEARCH_MODE)  // 自动 引导&扫描    
    {
        // 目标丢失,检测引导队列
        if(objArr.lose == true){
            cmdToTurntable(0, 0, 0x4);
           if(workMode == WORK_GUIDE_SEARCH_MODE){
                checkGuideTarget(NULL);
           }
           else
           {
               AlgorObjectArray aObjrctA = {};
               aObjrctA.trackMode = ALGOR_START_SEARCH_MODE;

               algor->algorRunCfg(&aObjrctA);
               algor->runImgAlgorProc();
               sendSearchCmdToTurntable();
           }

            return 0;
        }

        // 发现目标,转化为点选操作进行跟踪
        if (objArr.trackMode == ALGOR_CLICK_SELECT_MODE && objArr.nums > 0)
        {
            int index = -1;
            int maxArea = 0;
            // 取最大目标
            for (int i(0); i < objArr.nums; i++)
            {
                DetectRect rect = objArr.rect[i];
                if (rect.h * rect.w > maxArea)
                {
                    index = i;
                    maxArea = rect.h * rect.w;
                }
            }

            // 将目标坐标传入算法，相当于点选目标
            AlgorObjectArray aObjrctA;
            aObjrctA.nums = 1;
            aObjrctA.trackMode = ALGOR_CLICK_SELECT_MODE;
            aObjrctA.rect[0] = objArr.rect[index];

            algor->algorRunCfg(&aObjrctA);
            algor->runImgAlgorProc();
        }else if (algorStat == ALG_TRACKING_STATE && (objArr.nums == 1)){ 
            targetTrackAndReport(objArr);
        }else{
            // cmdToTurntable(0, 0, 0x4);
        }

    }

    return 0;
}

int netMsgServer::cmdToTurntable(int x, int y, int mode,int flag)
{
    static timeval tl = {};
    char turnTableCmd[32] = {};
    int offset = 0;

    turnTableCmd[offset++] = 0x8E;
    turnTableCmd[offset++] = mode;

    turnTableCmd[offset++] = (x >> 8) & 0xFF;
    turnTableCmd[offset++] = x & 0xFF;

    turnTableCmd[offset++] = (y >> 8) & 0xFF;
    turnTableCmd[offset++] = y & 0xFF;

    // 保留,跟踪状态下1有效，0无效
    turnTableCmd[offset++] = flag;

    turnTableCmd[offset++] = sumCheck((uint8_t *)turnTableCmd + 1, 6) & 0xFF;

    // static timeval tn = {};
    // gettimeofday(&tn, NULL);
    // for(int i = 0; i < offset; i++){
    //     printf("%02x ",turnTableCmd[i]);
    // }
    // printf("\n");

    //INFO_PRT("send turn table abs time %d\n", (tn.tv_sec - tl.tv_sec) * 1000 * 1000 + (tn.tv_usec - tl.tv_usec));
    //tl = tn;

    return ioNode[1].ioWrite(&ioNode[1], turnTableCmd, offset);
    //}

    // return -1;
}

int netMsgServer::guideAndSearch()
{
    if(guideCondVar.conditionWait(std::chrono::milliseconds(3000)) == 0){
        //1 如果粗跟处于跟踪态，暂时不处理引导信息 2 引导目标若2s未捕获停止搜索
        if(isGuideSerach == true || algorStat == ALG_TRACKING_STATE){
           INFO_PRT("target is locking or searching,wait...\n"); 
           return 0; 
        }

        // 引导目标获取
        struct  targetGuideCfg tg = {};
        {
            std::lock_guard<std::mutex> lock(tgqMutex);
            tg = tgq.front();
            tgq.pop();
        }

        // 调转转台至目标位置,记录当前摆扫位置
        if (isScaning == true)
        {
            AzSave = Az;
            EiSave = Ei;
            isScaning = false;
        }
        
        cmdToTurntable(tg.azimuth * 200, tg.pitch * 200, 0x06);

        // 等待转台调转
        usleep(100*1000);
        // 启动粗跟算法
        if (algor->algorIsRunning() == false)
        {
            AlgorObjectArray aObjrctA = {};
            aObjrctA.trackMode = ALGOR_START_SEARCH_MODE;

            algor->algorRunCfg(&aObjrctA);
            algor->runImgAlgorProc();
        }

        // 启动定时器，超时未搜索到目标将恢复摆扫，摆扫模式开发时再放开
        searchTimer.start(2000,0);
        isGuideSerach = true;
        INFO_PRT("recv guide target az %f, ph %f\n",tg.azimuth, tg.pitch);

    }

    return 0;
}

void netMsgServer::checkGuideTarget(void *arg)
{
    isGuideSerach = false;
    // 目标引导搜索超时，检查队列中是否还有目标需要引导
    if (algorStat != ALG_TRACKING_STATE)
    {
        {
            std::lock_guard<std::mutex> lock(tgqMutex);
            struct timeval now;
            gettimeofday(&now, NULL);
            while (!tgq.empty())
            {
                targetGuideCfg tgc = tgq.front();

                // 引导信息时效性检查
                if ((tgc.expTime.tv_sec * 1000 * 1000 + tgc.expTime.tv_usec) >= (now.tv_sec * 1000 * 1000 + now.tv_usec))
                {
                    // 存在需要引导目标，发送信号给guideAndSearch去做处理
                    INFO_PRT("find target need guide [%f,%f]\n", tgc.azimuth, tgc.pitch);
                    guideCondVar.conditionPub();
                    return;
                }
                tgq.pop();
            }
        }

        // 无引导目标
        INFO_PRT("no target need guide\n");
        isScaning = true;
        

        //INFO_PRT("guide search timeout, start scan\n");
    }
}


int netMsgServer::sumCheck(uint8_t *data, int length)
{
    int sum = 0;
    for (int i(0); i < length; i++)
    {
        sum += data[i];
    }
    return sum;
}

int netMsgServer::callStartDetect(const rapidjson::Value &reqJson)
{
    // if (algor.get() == nullptr)
    // {
    //     algor.reset(new imgAlgorManager(VPSS_GRP_ID_HK, VPSS_GRP_CHN_ALGOR, condVar));
    //     algor->managerInit();
    // }
    algorStat = ALG_RUNNING_SEARCH_STATE;
    algor->managerInit();
    AlgorObjectArray aObjrctA;
    aObjrctA.trackMode = ALGOR_START_SEARCH_MODE;
    algor->algorRunCfg(&aObjrctA);
    return algor->runImgAlgorProc();
}

int netMsgServer::callStopDetect(const rapidjson::Value &reqJson)
{
    workMode = WORK_MANUAL_SEARCH_MODE;
    memset(&m_objDetect, 0, sizeof(m_objDetect));
    return sendStopDetect();
}

int netMsgServer::callRoiDetect(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("x") && reqJson.HasMember("y") && reqJson.HasMember("w") && reqJson.HasMember("h"))
    {
        workMode = WORK_CILICK_SEARCH_MODE;
        // 忙发精跟踪停止指令,确保精跟已停止
        algor->stopImgAlgorProc();
        sendStopTrack();

        // 转台跟踪状态重置
        //cmdToTurntable(0, 0, 0x1, 0);
        cmdToTurntable(0,0,0x4);
        

        DetectRect rect = {reqJson["x"].GetInt(), reqJson["y"].GetInt(), reqJson["w"].GetInt(), reqJson["h"].GetInt(), 0};
        INFO_PRT("RoiDetect pos x %d y %d w %d h %d\n", rect.x, rect.y, rect.w, rect.h);

        AlgorObjectArray aObjrctA;
        aObjrctA.nums = 1;
        aObjrctA.rect[0] = rect;

        if (workMode == WORK_MANUAL_SEARCH_MODE)
        {
            // 优先寻找距离一定距离内最近的目标，如果没有则直接下发点选坐标
            double disXy = std::numeric_limits<double>::max();
            for (int i = 0; i < m_objDetect.nums; i++)
            {
                double disTemp = sqrt(pow(m_objDetect.rect[i].x + m_objDetect.rect[i].w / 2 - rect.x, 2) +
                                      pow(m_objDetect.rect[i].y + m_objDetect.rect[i].h / 2 - rect.y, 2));

                if (disTemp < 260 && disXy > disTemp)
                {
                    disXy = disTemp;
                    aObjrctA.rect[0] = m_objDetect.rect[i];
                }
            }
        }

        INFO_PRT("final roi detect rect x = %d,y = %d,w = %d,h = %d\n", aObjrctA.rect[0].x, aObjrctA.rect[0].y, aObjrctA.rect[0].w, aObjrctA.rect[0].h);

        
        aObjrctA.trackMode = ALGOR_CLICK_SELECT_MODE;

        algor->algorRunCfg(&aObjrctA);
        algor->runImgAlgorProc();
        workMode = WORK_CILICK_SEARCH_MODE;

        // 转台跟踪状态重置
        // cmdToTurntable(0, 0, 0x1, 0);
        cmdToTurntable(0,0,0x4);
    }
    return 0;
}

int netMsgServer::callSetTurnTableParam(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("tiltUp") && reqJson["tiltUp"].IsInt() && reqJson.HasMember("tiltDown") && reqJson["tiltDown"].IsInt() &&
        reqJson.HasMember("tiltSpd") && (reqJson["tiltSpd"].IsDouble() || reqJson["tiltSpd"].IsInt()) && reqJson.HasMember("panSpd") && reqJson["panSpd"].IsInt() &&
        reqJson.HasMember("panRight") && reqJson["panRight"].IsInt() && reqJson.HasMember("panLeft") && reqJson["panLeft"].IsInt())
    {

        struct turnTableScanCfg cfg;
        cfg.tiltUp = reqJson["tiltUp"].GetInt();
        cfg.tiltDown = reqJson["tiltDown"].GetInt();
        cfg.tiltSpd = reqJson["tiltSpd"].IsDouble() ? reqJson["tiltSpd"].GetDouble() : reqJson["tiltSpd"].GetInt();
        cfg.panLeft = reqJson["panLeft"].GetInt();
        cfg.panRight = reqJson["panRight"].GetInt();
        cfg.panSpd = reqJson["panSpd"].GetInt();

        // 参数检查，将输入参数限定在合理范围内
        cfg.tiltUp = (cfg.tiltUp > TURNTABLE_UP_THRESHOLD) ? TURNTABLE_UP_THRESHOLD : (cfg.tiltUp < TURNTABLE_DOWN_THRESHOLD) ? TURNTABLE_DOWN_THRESHOLD
                                                                 : cfg.tiltUp;
        cfg.tiltDown = (cfg.tiltDown > TURNTABLE_UP_THRESHOLD) ? TURNTABLE_UP_THRESHOLD : (cfg.tiltDown < TURNTABLE_DOWN_THRESHOLD) ? TURNTABLE_DOWN_THRESHOLD
                                                                       : cfg.tiltDown;
        cfg.tiltSpd = (cfg.tiltSpd > 10.) ? 10. : (cfg.tiltSpd < 0.) ? 0.
                                                                     : cfg.tiltSpd;

        cfg.panLeft = (cfg.panLeft > TURNTABLE_LEFT_THRESHOLD) ? TURNTABLE_LEFT_THRESHOLD : (cfg.panLeft < TURNTABLE_RIGHT_THRESHOLD) ? TURNTABLE_RIGHT_THRESHOLD
                                                                    : cfg.panLeft;
        cfg.panRight = (cfg.panRight > TURNTABLE_LEFT_THRESHOLD) ? TURNTABLE_LEFT_THRESHOLD : (cfg.panRight < TURNTABLE_RIGHT_THRESHOLD) ? TURNTABLE_RIGHT_THRESHOLD
                                                                       : cfg.panRight;
        cfg.panSpd = (cfg.panSpd > 60) ? 60 : (cfg.panSpd < 0) ? 0
                                                               : cfg.panSpd;

        if (cfg.tiltUp < cfg.tiltDown || cfg.panLeft < cfg.panRight)
        {
            ERR_PRT("error scan param up %d down %d, left %d, right %d\n", cfg.tiltUp, cfg.tiltDown, cfg.panLeft, cfg.panRight);
            return -1;
        }

        sysRunCfg.panLeft = cfg.panLeft;
        sysRunCfg.panRight = cfg.panRight;
        sysRunCfg.panSpd = cfg.panSpd;
        sysRunCfg.tiltDown = cfg.tiltDown;
        sysRunCfg.tiltSpd = cfg.tiltSpd;
        sysRunCfg.tiltUp = cfg.tiltUp;

        jsonConfTool<DevSysRunCfg>::SerializeJson devToJson = devCfgToJson;
        devCfgTool.saveCfg(sysRunCfg, devToJson);

        // 设置转台摆扫角度
        int offset = 0;
        uint8_t cmd[8] = {};
        cmd[offset++] = 0x8E;
        cmd[offset++] = 0x2;
        cmd[offset++] = cfg.panLeft;
        cmd[offset++] = cfg.panRight;
        cmd[offset++] = cfg.tiltDown;
        cmd[offset++] = cfg.tiltUp;
        cmd[offset++] = 0x0;

        cmd[offset++] = sumCheck(cmd + 1, 6) & 0xFF;

        if (ioNode[1].ioWrite(&ioNode[1], (char *)cmd, offset) != offset)
        {
            ERR_PRT("error send scan param to turn table\n");
        }

        // 等待转台响应
        usleep(100);

        // 设置摆扫速度
        memset(cmd, 0, 8);
        offset = 0;

        cmd[offset++] = 0x8E;
        cmd[offset++] = 0x3;
        cmd[offset++] = cfg.panSpd;       // 0-60度。
        cmd[offset++] = cfg.tiltSpd * 10; // 0 - 10度。步进0.1度。 * 10 放大
        cmd[offset++] = 0;
        cmd[offset++] = 0;
        cmd[offset++] = 0;
        cmd[offset++] = sumCheck(cmd + 1, 6) & 0xFF;

        if (ioNode[1].ioWrite(&ioNode[1], (char *)cmd, offset) != offset)
        {
            ERR_PRT("error send speed param to turn table\n");
        }

        return 0;
    }

    return -1;
}

int netMsgServer::callStartAutoDetect(const rapidjson::Value &reqJson)
{
    isScaning = true;
    workMode = WORK_AUTO_SEARCH_MODE;
    // 发送摆扫指令
    sendSearchCmdToTurntable();


    // 启动搜索算法
    algor->managerInit();
    AlgorObjectArray aObjrctA;
    aObjrctA.trackMode = ALGOR_START_SEARCH_MODE;
    algor->algorRunCfg(&aObjrctA);
    return algor->runImgAlgorProc();
}

int netMsgServer::callStopAutoDetect(const rapidjson::Value &reqJson)
{
    workMode = WORK_MANUAL_SEARCH_MODE;
    // 转台停止摆扫
    cmdToTurntable(0, 0, 0x5);

    // 停止搜索算法

    return sendStopDetect();
}



int netMsgServer::callTargetGuidance(const rapidjson::Value &reqJson)
{
    
    // if(workMode != WORK_GUIDE_SEARCH_MODE){
    //     INFO_PRT("error no auto detect mode\n");
    //     return -1;
    // }

    if (reqJson.HasMember("azimuth") && reqJson["azimuth"].IsFloat() &&
        reqJson.HasMember("pitch") && reqJson["pitch"].IsFloat() &&
        reqJson.HasMember("exp") && reqJson["exp"].IsInt()){
        
        struct targetGuideCfg tgc = {};
        //目标方位俯仰
        tgc.azimuth = reqJson["azimuth"].GetFloat();
        if (tgc.azimuth > 90 || tgc.azimuth < -90)
        {
            return -1;
        }

        tgc.pitch = reqJson["pitch"].GetFloat();
        if (tgc.pitch < -10 || tgc.pitch > 50)
        {
            return -1;
        }

        workMode = WORK_GUIDE_SEARCH_MODE;
        // 计算出信息过期时间
        struct timeval now;
        gettimeofday(&now,NULL);

        int expMs = reqJson["exp"].GetInt();
        now.tv_sec += expMs/1000;
        now.tv_usec += expMs%1000*1000;
        tgc.expTime = now;


        {
            std::lock_guard<std::mutex> lock(tgqMutex);
            tgq.push(tgc);
        }
        // 发送信号
        guideCondVar.conditionPub();

        return 0;  
    }

    return -1;
}

int netMsgServer::callIngnoreTarget(const rapidjson::Value &reqJson)
{
    if(workMode == 2){
        // 停止跟踪，查询下一引导目标
        sendStopDetect();
        cmdToTurntable(0, 0, 0x4);
        checkGuideTarget(NULL);
        return 0;
    }

    return -1;
}

int netMsgServer::callTurntableTrackLimit(const rapidjson::Value &reqJson)
{

    if (reqJson.HasMember("tiltUp") && reqJson["tiltUp"].IsFloat()){
        sysRunCfg.trackTitleUpLimit = reqJson["tiltUp"].GetFloat();
    }

    if (reqJson.HasMember("tiltDown") && reqJson["tiltDown"].IsFloat()){
        sysRunCfg.trackTitleDownLimit = reqJson["tiltDown"].GetFloat();
    }

    if (reqJson.HasMember("panLeft") && reqJson["panLeft"].IsFloat()){
        sysRunCfg.trackPanLeftLimit = reqJson["panLeft"].GetFloat();
    }

    if (reqJson.HasMember("panRight") && reqJson["panRight"].IsFloat()){
        sysRunCfg.trackPanRightLimit = reqJson["panRight"].GetFloat();
    }

    INFO_PRT("set sys track limit up %f,down %f,left %f,right %f\n",
        sysRunCfg.trackTitleUpLimit,sysRunCfg.trackTitleDownLimit,sysRunCfg.trackPanLeftLimit,sysRunCfg.trackPanRightLimit);
    return 0;
}

int netMsgServer::callSetSystime(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("date") && reqJson["date"].IsString())
    {   
        char cmd[128] = {};
        sprintf(cmd, "date -s \"%s\"", reqJson["date"].GetString());
        system(cmd);


        // 简单判断下时间是否设置成功 1970 + 50 = 2020
        struct timeval now;
        gettimeofday(&now,NULL);
        if(now.tv_sec < 60 * 60 * 24 * 365 * 50){
            ERR_PRT("error set systime %s\n",reqJson["date"].GetString());
            return -1;
        }
        
    }

    return 0;
}

int netMsgServer::callCorrectOffset(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("trackOffsetX") && reqJson["trackOffsetX"].IsInt(),
        reqJson.HasMember("trackOffsetY") && reqJson["trackOffsetY"].IsInt(),
        reqJson.HasMember("detectOffsetX") && reqJson["detectOffsetX"].IsInt(),
        reqJson.HasMember("detectOffsetY") && reqJson["detectOffsetY"].IsInt())
    {

        sysRunCfg.trackOffsetX = reqJson["trackOffsetX"].GetInt();
        sysRunCfg.trackOffsetY = reqJson["trackOffsetY"].GetInt();
        sysRunCfg.detectOffsetX = reqJson["detectOffsetX"].GetInt();
        sysRunCfg.detectOffsetY = reqJson["detectOffsetY"].GetInt();

        INFO_PRT("trackOffsetX %d,trackOffsetY %d,detectOffsetX %d,detectOffsetY %d\n",
                 sysRunCfg.trackOffsetX, sysRunCfg.trackOffsetY, sysRunCfg.detectOffsetX, sysRunCfg.detectOffsetY);

        jsonConfTool<DevSysRunCfg>::SerializeJson devToJson = devCfgToJson;
        devCfgTool.saveCfg(sysRunCfg, devToJson);

        
        // sendTrackOffsetCorrect();
        return 0;
    }

    return -1;
}


/*录像功能*/
int netMsgServer::callVideoRecord(const rapidjson::Value &reqJson)
{
	if (reqJson.HasMember("videoRecordEn") && reqJson["videoRecordEn"].IsInt() &&
		reqJson.HasMember("videoType") && reqJson["videoType"].IsInt() &&
		reqJson.HasMember("algEn") && reqJson["algEn"].IsInt()
		) {

		if (reqJson["videoRecordEn"].GetInt() == 1) {
			if (reqJson["algEn"].GetInt() == VIDEO_RECORD_ALG_FRONT) {
				sysRunCfg.recordAlgEn = false;
			} else if (reqJson["algEn"].GetInt() == VIDEO_RECORD_ALG_BACK) {
				sysRunCfg.recordAlgEn = true;
			}
		
			if (reqJson["videoType"].GetInt() == VIDEO_RECORD_YUV ||
				reqJson["videoType"].GetInt() == VIDEO_RECORD_H264 ||
				reqJson["videoType"].GetInt() == VIDEO_RECORD_JPEG) {
				mVideoRecord->StartVideoRecord((VideoRecordType)reqJson["videoType"].GetInt());
				sysMemAndRecordStatusReport(1);
			}
				
		} else {
			mVideoRecord->StopVideoRecord();
			sysMemAndRecordStatusReport(0);
		}
	}

	return 0;
}

int netMsgServer::callVideoRecordStatus(const rapidjson::Value &reqJson)
{
	if (sysRunCfg.h264Record || sysRunCfg.jpegRecord || sysRunCfg.yuvRecord) {
		sysMemAndRecordStatusReport(1);
	} else {
		sysMemAndRecordStatusReport(0);
	}

	return 0;
}

int netMsgServer::callSetLasetStat(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("laserAttack") && reqJson["laserAttack"].IsBool())
    {
        algor->setLaserStat(reqJson["laserAttack"].GetBool());
    }
    return 0;
}

int netMsgServer::sendSearchCmdToTurntable()
{
    INFO_PRT("scan conf panLeft %d,panRight %d,tiltDown %d,tiltUp %d,panSpd %d,tiltSpd %f\n",
        sysRunCfg.panLeft,sysRunCfg.panRight,sysRunCfg.tiltDown,sysRunCfg.tiltUp,sysRunCfg.panSpd,sysRunCfg.tiltSpd * 10);
    // 配置摆扫参数
    // 设置转台摆扫角度
    int offset = 0;
    uint8_t cmd[32] = {};
    cmd[offset++] = 0x8E;
    cmd[offset++] = 0x2;
    cmd[offset++] = sysRunCfg.panLeft;
    cmd[offset++] = sysRunCfg.panRight;
    cmd[offset++] = sysRunCfg.tiltDown;
    cmd[offset++] = sysRunCfg.tiltUp;
    cmd[offset++] = 0x0;

    cmd[offset++] = sumCheck(cmd + 1, 6) & 0xFF;

    if (ioNode[1].ioWrite(&ioNode[1], (char *)cmd, offset) != offset)
    {
        ERR_PRT("error send scan param to turn table\n");
    }

    // 设置摆扫速度
    usleep(50 * 1000);

    offset = 0;
    cmd[offset++] = 0x8E;
    cmd[offset++] = 0x3;
    cmd[offset++] = sysRunCfg.panSpd;       // 0-60度。
    cmd[offset++] = sysRunCfg.tiltSpd * 10; // 0 - 10度。步进0.1度。 * 10 放大
    cmd[offset++] = 0;
    cmd[offset++] = 0;
    cmd[offset++] = 0;
    cmd[offset++] = sumCheck(cmd + 1, 6) & 0xFF;

    if (ioNode[1].ioWrite(&ioNode[1], (char *)cmd, offset) != offset)
    {
        ERR_PRT("error send speed param to turn table\n");
    }

    // 向转台发送开始摆扫指令
    usleep(50 * 1000);
    cmdToTurntable(sysRunCfg.panLeft*100,sysRunCfg.tiltUp*100,0x0);
    return 0;
}

int netMsgServer::sendStopTrack()
{
    rapidjson::Document repJson;
    repJson.SetObject();

    repJson.AddMember("cmd", rapidjson::StringRef("stopTrackTarget"), repJson.GetAllocator());
    repJson.AddMember("id", 1, repJson.GetAllocator());

    rapidjson::Value extParam(rapidjson::Type::kObjectType);
    repJson.AddMember("param", extParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    const char *repStr = buffer.GetString();
    // 直接发送到精跟板网络端口
    return netUdp::netUdpSend(ioNode[2].nodeFd, repStr, buffer.GetSize(), sysRunCfg.trackBoardIP, PORT_TRACK_BOARD);
}

int netMsgServer::sendStopDetect()
{
    algor->stopImgAlgorProc();

    // 清空跟踪目标框
    AlgorObjectArray obj = {};
    osd_detect_update(obj);

    // 停止精跟
    sendStopTrack();

    // 停止识别后，向转台发送 0，停止转动。
    report(obj);

    algorStat = ALG_NO_RUN_STATE;
    return 0;
}

int netMsgServer::sendTrackOffsetCorrect()
{
    rapidjson::Document repJson;
    repJson.SetObject();

    rapidjson::Document::AllocatorType &allocator = repJson.GetAllocator();

    repJson.AddMember("cmd", rapidjson::StringRef("correctImgOffset"), repJson.GetAllocator());
    repJson.AddMember("id", 1, repJson.GetAllocator());

    rapidjson::Value extParam(rapidjson::Type::kObjectType);

    extParam.AddMember("xOffset", sysRunCfg.trackOffsetX, allocator);
    extParam.AddMember("yOffset", sysRunCfg.trackOffsetY, allocator);

    repJson.AddMember("param", extParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    netUdp::netUdpSend(ioNode[2].nodeFd, buffer.GetString(), buffer.GetSize(), sysRunCfg.trackBoardIP, PORT_TRACK_BOARD);
    return 0;
}

int netMsgServer::sysStatusReport()
{
    usleep(30 * 1000);

	if (mVideoRecord->CheckSysMemState(SYS_MEM_RESERVE_SIZE) < 0) {
		mVideoRecord->StopVideoRecord();
		sysMemAndRecordStatusReport(0);
	}

    rapidjson::Document repJson;
    repJson.SetObject();

    rapidjson::Document::AllocatorType &allocator = repJson.GetAllocator();

    repJson.AddMember("cmd", rapidjson::StringRef("detectBoardStatus"), repJson.GetAllocator());
    repJson.AddMember("id", 1, repJson.GetAllocator());

    rapidjson::Value extParam(rapidjson::Type::kObjectType);

    extParam.AddMember("detectStats", algorStat.load(), repJson.GetAllocator());
    extParam.AddMember("workMode", workMode.load(), repJson.GetAllocator());

    rapidjson::Value targetPos;
    targetPos.SetArray();
    for (int i = 0; i < m_objDetect.nums; i++)
    {
        rapidjson::Value pos;
        pos.SetArray();
        pos.PushBack(m_objDetect.rect[i].x, allocator).PushBack(m_objDetect.rect[i].y, allocator).PushBack(m_objDetect.rect[i].w, allocator).PushBack(m_objDetect.rect[i].h, allocator);
        targetPos.PushBack(pos, allocator);
    }

    extParam.AddMember("targetPos", targetPos, allocator);

    repJson.AddMember("param", extParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    const char *repStr = buffer.GetString();

    // 向上汇报系统状态
    int ret = ioNode[2].ioWrite(&ioNode[2], repStr, buffer.GetSize());
    if (ret <= 0)
    {
        ERR_PRT("error send sys report status\n");
    }
    return 0;
}

int netMsgServer::sysMemAndRecordStatusReport(int recordStatus)
{
    rapidjson::Document repJson;
    repJson.SetObject();

    rapidjson::Document::AllocatorType &allocator = repJson.GetAllocator();

    repJson.AddMember("cmd", rapidjson::StringRef("videoRecordState"), repJson.GetAllocator());
    repJson.AddMember("id", 1, repJson.GetAllocator());

    rapidjson::Value extParam(rapidjson::Type::kObjectType);

	uint64_t total_space = 0, free_space = 0, available_space = 0, use_space = 0;
	mVideoRecord->GetSysMemInfo(total_space, free_space, available_space, use_space);

	extParam.AddMember("sysBoard", 0, repJson.GetAllocator());
    extParam.AddMember("recordState", recordStatus, repJson.GetAllocator());
    extParam.AddMember("memorySize", total_space, repJson.GetAllocator());
	extParam.AddMember("memoryUsed", use_space, repJson.GetAllocator());

    repJson.AddMember("param", extParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    const char *repStr = buffer.GetString();

    // 向上汇报系统状态
    int ret = ioNode[2].ioWrite(&ioNode[2], repStr, buffer.GetSize());
    if (ret <= 0)
    {
        ERR_PRT("error send sys report status\n");
    }

	return 0;
}

int netMsgServer::daemon()
{
    // AlgorObjectArray objArr = {};
    if (condVar.conditionWait(std::chrono::milliseconds(100), m_objDetect) == 0)
    {
        // 目标框绘制
        osd_detect_update(m_objDetect);

        report(m_objDetect);
    }

    return 0;
}
