#include "msgServer.h"
#include "mlog4cplus.h"
#include "capture_init.h"
#include "algorBase.h"
#include "nodeCommonDef.h"
#include <sys/time.h>

#include "../rapidjson/writer.h"
#include "../rapidjson/stringbuffer.h"

#define TURN_TABLE_SCAN_PARAM  "turnTableCfg"

extern short m_raw_x ;
extern short m_raw_y ;
extern DevSysRunCfg sysRunCfg;

#define DETECT_IMAGE_WIDTH      1920
#define DETECT_IMAGE_HEIGHT     1440

#define MAX_NUM_COM_DEVIDE  2
#define MAX_NUM_NET_DEVIDE  2
#define MAX_NUM_DEVIDE  (MAX_NUM_COM_DEVIDE + MAX_NUM_NET_DEVIDE)

static struct serialDevice comDev[MAX_NUM_COM_DEVIDE] = {
    {
        "/dev/ttyAMA4",115200,1,'N',0,8,0
    },
    {
        "/dev/ttyAMA3",9600,1,'N',0,8,0
    }
};


static struct netDevice netDev[MAX_NUM_NET_DEVIDE] = {
    {"0.0.0.0",17100,"0.0.0.0",16519},        // 通信程序
    {"0.0.0.0",17101,"0.0.0.0",16517},        // 摆镜通信程序
    
};

static struct deviceNode ioNode[MAX_NUM_DEVIDE] = {
    {-1, 0,{.serInfo = &comDev[0]}, ioSerialWrite, ioSerialClose, ioSerialInit},        // 摆镜通信串口
    {-1, 3,{.netInfo = &netDev[1]}, ioInetWrite, ioInetClose, ioInetInit},              // 摆镜指令透传网口
    {-1, 10,{.netInfo = &netDev[0]}, ioInetWrite, ioInetClose, ioInetInit},             // 精跟网络通信口
    {-1, 4,{.serInfo = &comDev[1]}, ioSerialWrite, ioSerialClose, ioSerialInit}         // 调焦镜
};

netMsgServer::netMsgServer():
    quitFlag(false),compensateX(1050),compensateY(350),detectLoseCnt(0),devCfgTool(sysDevCfgName),onvifCfgTool(onvifDevCfgName)
{
    memset(&boardStatus, 0, sizeof(boardStatus));
    
    jsonCall.insert(std::make_pair("startTrackTarget", std::bind(&netMsgServer::callStartTrack, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("stopTrackTarget", std::bind(&netMsgServer::callStopTrack, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("correctImgOffset", std::bind(&netMsgServer::callCorrectOffset, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("targetPos", std::bind(&netMsgServer::callTargetPos, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("setSystime", std::bind(&netMsgServer::callSetSystime, this, std::placeholders::_1)));
	jsonCall.insert(std::make_pair("videoRecord", std::bind(&netMsgServer::callVideoRecord, this, std::placeholders::_1)));
	jsonCall.insert(std::make_pair("videoRecordState", std::bind(&netMsgServer::callVideoRecordStatus, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("trackEccentricTarget", std::bind(&netMsgServer::callTrackEccentricTarget, this, std::placeholders::_1)));
    jsonCall.insert(std::make_pair("setLaserStat", std::bind(&netMsgServer::callSetLasetStat, this, std::placeholders::_1)));


    mirrorPIDInit();

    memset(&sysRunCfg, 0, sizeof(sysRunCfg));

    jsonConfTool<DevSysRunCfg>::DeserializeJson fromJson = devCfgFromJson;
    jsonConfTool<DevSysRunCfg>::DeserializeJson toJson = devCfgToJson;
    jsonConfTool<DevSysRunCfg>::DefaultCfg defaultCfgFun = genDefaultDevCfg;

    jsonConfTool<DevSysRunCfg>::DeserializeJson fromJsonOnvif = onvifCfgFromJson;

    devCfgTool.loadCfg(sysRunCfg, fromJson, defaultCfgFun);
    onvifCfgTool.loadCfg(sysRunCfg, fromJsonOnvif, defaultCfgFun);
    devCfgTool.saveCfg(sysRunCfg, toJson);

    compensateX = sysRunCfg.offsetX;
    compensateY = sysRunCfg.offsetY;
    
    INFO_PRT("compensateX %d,compensateY %d\n",compensateX,compensateY);
    INFO_PRT("xTrackOffset %d,yTrackOffset %d\n",sysRunCfg.xTrackEccentric,sysRunCfg.yTrackEccentric);

}

netMsgServer::~netMsgServer()
{
    INFO_PRT("\n");
}

int netMsgServer::cmdParse(const char* data,int length,std::string &repStr){
    // 0x8E xx xx xx xx 0xE8
    if (length <= 0 || data == nullptr)
    {
        ERR_PRT("serial fd error read data\n");
        return 0;
    }

    //INFO_PRT("recv json %s\n",data);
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
        ERR_PRT("error no such cmd %s\n",cmd);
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

    //INFO_PRT("cmd %s\n",cmd);
    if(strcmp(cmd,"targetPos") ==  0){
        return 0;
    }

    repStr = buffer.GetString();
  //  INFO_PRT("repStr json %s\n",repStr.data());
    return 0;
}

int netMsgServer::protocalParse(int fd ,const char *data, int length, std::string &repStr)
{
    if(length <= 0 || data == nullptr){
        ERR_PRT("serial fd error read data\n");
        return 0;
    }

    int devIndex = -1;
    for(int i(0);i<MAX_NUM_DEVIDE;i++){
        if(ioNode[i].nodeFd == fd){
            devIndex = ioNode[i].nodeIndex;
            break;
        }
    }

    switch (devIndex)
    {
    case 0:
    {        
        static int index = 0;
        static char dataBuf[128] = {};

        if(length < 128 - index){
            memcpy(dataBuf + index,data,length);
            index += length;
        }

        for (int i(0); i < index - 1; i++)
        {
            if (dataBuf[i] == 0x7E && dataBuf[i + 1] == 0x7E)
            {
                if (index - i > (8 + 2))
                {
                    miroXAngle = *((float *)(dataBuf + i + 2)) ;
                    miroYAngle = *((float *)(dataBuf + i + 6)) ;
                    // printf("data: %x %x %x %x %x %x %x %x %x %x\n",dataBuf[i],dataBuf[i + 1],dataBuf[i + 2],dataBuf[i + 3],dataBuf[i + 4],dataBuf[i + 5],
                    //                                          dataBuf[i + 6],dataBuf[i + 7],dataBuf[i + 8],dataBuf[i + 9]);
                    // INFO_PRT("x %f,y %f\n",miroXAngle,miroYAngle);

                    index = 0;
                    ioNode[1].ioWrite(&ioNode[1],data + i,20);
                    break;
                }else{
                    break;
                }
            }
        }    
    }
        break;
    case 3:
        ioNode[0].ioWrite(&ioNode[0],data,length);
        break;
    case 4:
        break;
    case 10:
        cmdParse(data,length,repStr);
        break;
    default:
        ERR_PRT("error no index %d\n",devIndex);
        break;
    }

    return 0;
}

int netMsgServer::serverInit()
{
    for (int i(0); i < MAX_NUM_DEVIDE; i++)
    {
        ioNode[i].nodeFd = ioNode[i].ioInit(&ioNode[i], this);
        if (ioNode[i].nodeFd <= 0)
        {
            ERR_PRT("error init dev %s\n",ioNode[i].nodeIndex);
            return -1;
        }
    }

    thrRecvMsg.reset(new ThreadHelper(std::bind(&netMsgServer::daemon,this)));
    thrSysStatus.reset(new ThreadHelper(std::bind(&netMsgServer::sysStatusReport,this)));
	mVideoRecord.reset(new VideoRecord(VI_PIPE_HK, VI_CHN_HK, VENC_H264_FILE_CHN));

    algor.reset(new imgAlgorManager(VPSS_GRP_ID_HK,VPSS_GRP_CHN_ALGOR,condVar));
    algor->managerInit();
    return 0;
}

int netMsgServer::serverClose()
{
   
    return 0;
}


int netMsgServer::report(DetectRect& rect)
{
    if(rect.w <= 0 || rect.h <= 0 || rect.x <= 0 || rect.y <= 0){
        return 0;
    }

    // static FILE* fp = fopen("/mnt/track.txt","wb+");
    // static char buf[1024] = {};
    // static int index = 0;
    // static timeval tl = {};

    int offset = 0;
    uint8_t reportData[8] = {};

    // int xPos = (rect.x + rect.w/2) - IMAGE_HK_VIS_WIDTH/2 ;
    // int yPos =  IMAGE_HK_VIS_HEIGHT/2 - (rect.y + rect.h/2);
    // 偏移跟踪计算
    int xPos = (rect.x + rect.w/2) - sysRunCfg.xTrackEccentric ;
    int yPos =  sysRunCfg.yTrackEccentric - (rect.y + rect.h/2); 

    // static timeval tn = {};
    // gettimeofday(&tn,NULL);

    // index += snprintf(buf + index,1024- index,"%ld,%d,%d\n",(tn.tv_sec - tl.tv_sec)*1000 + (tn.tv_usec - tl.tv_usec)/1000,xPos,yPos);
    // if(index > 1000){
    //     fwrite(buf,1,index,fp);
    //     index = 0;
    //     memset(buf,0,1024); 
    // }
    // tl = tn;

    // 由像素坐标转为快返镜角度
    int raw_x  = 0,raw_y = 0;
    mirrorPID(xPos,yPos,raw_x,raw_y,0);
    //INFO_PRT("x %d,y %d, mx %d,my %d\n", xPos,yPos,raw_x,raw_y);

    
    //帧头
    reportData[offset++] = 0x7E;

    // 方位（快反镜X轴）引导数据 高八位 低八位
    reportData[offset++] = (raw_x>>8)&0xFF;
    reportData[offset++] = raw_x&0xFF;

    // 俯仰（快反镜Y轴）引导数据 高八位 低八位
    reportData[offset++] = (raw_y>>8)&0xFF;
    reportData[offset++] = raw_y&0xFF;

    //触发延迟（0～25.5ms）
    reportData[offset++] = 0x00;

    //工作模式（定点模式）
    reportData[offset++] = 0x0E;

    //校验和（byte2~byte7）
    uint32_t sumCheck = 0;
    for(int i(1);i<offset;i++){
        sumCheck += reportData[i];
    }

    reportData[offset++] = sumCheck&0xFF;

    return ioNode[0].ioWrite(&ioNode[0],(const char*)reportData,offset);

}

float mirrorX = 0, mirrorY = 0;
float k_x1=0.5;
float k_x2=0.02;
float k_y1=0.5;
float k_y2=0.02;
int netMsgServer::mirrorPID(int xPos, int yPos, int &mx, int &my,int frameCnt)
{
    mirrorCtller_x.fIn = xPos;
    mirrorCtller_y.fIn = yPos;

    controlle_leadLag_cal(&mirrorCtller_x);
    controlle_leadLag_cal(&mirrorCtller_y);


    mx = -(mirrorCtller_y.fOut);
    my = -(mirrorCtller_x.fOut);
    




    return 0;

    int dis = std::sqrt(xPos*xPos + yPos*yPos); 
    if(dis < 30)
    {
        k_x1 = 0.182125;
        k_y1 = 0.182125;

    }
    else if( 30 < dis < 60)
    {
        k_x1 = 0.04125*2;
        k_y1 = 0.04125*2;
    }
    else
    {
        k_x1 = 0.04125;
        k_y1 = 0.04125;
    }

    if(frameCnt == 0){ //进入跟踪后第一帧清零
      //mirrorX_x=0;
      mirrorX = 0;
      mirrorY = 0;
    }
    else
    {
        // ding dian
        // float mirrorX_Speed = 0,mirrorY_Speed = 0;
        // mirrorX_Speed = -yPos * k_x1;
        // mirrorX = mirrorX + mirrorX_Speed;

        // mirrorY_Speed = -xPos * k_y1;
        // mirrorY = mirrorY + mirrorY_Speed;

        
        float mirrorX_Speed = 0,mirrorY_Speed = 0;
        mirrorX_Speed = -yPos * k_x1;
        mirrorX =  mirrorX_Speed;
        mirrorY_Speed = -xPos * k_y1;
        mirrorY =   mirrorY_Speed;
    
    }
    mx = int(mirrorX);
    my = int(mirrorY);

    return 0;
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

int netMsgServer::mirrorReturnToZero()
{
    char reportData[32] = {};
    int offset = 0;
    reportData[offset++] = 0x7E;

    // 方位（快反镜X轴）引导数据 高八位 低八位
    reportData[offset++] = 0;
    reportData[offset++] = 0;

    // 俯仰（快反镜Y轴）引导数据 高八位 低八位
    reportData[offset++] = 0;
    reportData[offset++] = 0;

    //触发延迟（0～25.5ms）
    reportData[offset++] = 0;

    //工作模式（定点模式）
    reportData[offset++] = 0;

    int sum = sumCheck((uint8_t*)reportData+1,offset);
    reportData[offset++] = sum & 0xFF;
    
    return ioNode[0].ioWrite(&ioNode[0],reportData,offset);
}

int netMsgServer::stopTrack()
{
    INFO_PRT(" callStopTrack \n");
    algor->stopImgAlgorProc();

    // 清除目标框
    // AlgorResult objArr = {};
    // objArr.nums = 0;
    // osd_detect_update(objArr);

    // 摆镜位置归零
    mirrorReturnToZero();
    memset(&targetPos,0,sizeof(DetectRect));

    mirrorPIDInit();

    trackCnt = 0;
    detectLoseCnt = 0;
    return 0;
}

int netMsgServer::startTrack()
{
    if(targetPos.x == 0 || targetPos.y == 0 || targetPos.w == 0 || targetPos.h == 0){
        ERR_PRT("target position is zero\n");
        targetPos.x = 960;
        targetPos.y = 256;
        targetPos.w = 30;
        targetPos.h = 30;
        //return -1;
    }

    // 摆镜位置归零
    mirrorReturnToZero();
   
    // 中心点的坐标
    INFO_PRT("target pos in detect x %d,y %d,w %d,h %d\n", targetPos.x, targetPos.y, targetPos.w, targetPos.h);

    DetectRect rect;
    rect.x = ((targetPos.x + targetPos.w / 2) - 1920 / 2) * 225 / 35.0 + compensateX - 960;
    rect.y = (1440 / 2 - (targetPos.y + targetPos.h / 2)) * 225 / 35.0 - compensateY + 256;

    rect.w = targetPos.w * 225 / 35.; // 225/35 精跟焦距/粗跟焦距
    rect.h = targetPos.h * 225 / 35.;

    //  转换为左顶点
    rect.x += IMAGE_HK_VIS_WIDTH / 2 - rect.w / 2;
    rect.y = (IMAGE_HK_VIS_HEIGHT / 2 - rect.y) - rect.h / 2;

    INFO_PRT("convert pos to track x= %d, y = %d,w = %d,h = %d\n", rect.x, rect.y, rect.w, rect.h);


    algor->imgAlgorCfg(&rect);
    algor->runImgAlgorProc();

    return 0;
}

int netMsgServer::mirrorPIDInit()
{
    controller_leadag_init(&mirrorCtller_x, 0.1, 1, 0.01, 0.006, 100, -100);
    controller_leadag_init(&mirrorCtller_y, 0.1, 1, 0.01, 0.006, 100, -100);
    return 0;
}

int netMsgServer::lensFocusParse(char *data, int length)
{
    if(length > 0){
        
        if(data[length - 1] == '\n'){

        }
    }

    return 0;
}

int netMsgServer::callStartTrack(const rapidjson::Value &reqJson)
{  
    return startTrack();
}

int netMsgServer::callStopTrack(const rapidjson::Value &reqJson)
{
    
    stopTrack();
    return 0;
}

int netMsgServer::callCorrectOffset(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("x") && reqJson.HasMember("y"))
    {
        compensateX = reqJson["xOffset"].GetInt();
        compensateY = reqJson["yOffset"].GetInt();
    }
    return 0;
}

int netMsgServer::callTargetPos(const rapidjson::Value &reqJson)
{
    
    const int thresholdLose = 40;

    if (reqJson.HasMember("x") && reqJson["x"].IsInt() && reqJson.HasMember("y") && reqJson["y"].IsInt() &&
        reqJson.HasMember("w") && reqJson["w"].IsInt() && reqJson.HasMember("h") && reqJson["h"].IsInt())
    {
        
        targetPos = {reqJson["x"].GetInt(), reqJson["y"].GetInt(), reqJson["w"].GetInt(), reqJson["h"].GetInt(), 0};

        // 增加跟踪算法自启判断，根据脱靶量进行判断
        if (abs(targetPos.x + targetPos.w / 2 - DETECT_IMAGE_WIDTH / 2) < 60 && abs(targetPos.y + targetPos.h / 2 - DETECT_IMAGE_HEIGHT / 2) < 60)
        {
            trackCnt++;
            detectLoseCnt = 0;
            
            if (trackCnt == thresholdLose)
            {
                // 开始跟踪
                startTrack();
                INFO_PRT("detect track cnt %d, start track\n", trackCnt);
            }
        }
        else
        {
            trackCnt = 0;
        
            // 粗跟闭环异常，停止精跟闭环
            if( algor->algorIsRunning() && detectLoseCnt++ > thresholdLose*3){
                stopTrack();
                detectLoseCnt = 0;
                INFO_PRT("detect lose target cnt %d, stop track\n",thresholdLose);
            }
        }

        float sensorInfo[4];

        sensorInfo[0] = reqJson.HasMember("Az")?reqJson["Az"].GetFloat():0;
        sensorInfo[1] = reqJson.HasMember("Ei")?reqJson["Ei"].GetFloat():0;

        sensorInfo[2] = miroXAngle;
        sensorInfo[3] = miroYAngle;

        algor->updateSensorInfo(sensorInfo,sizeof(sensorInfo));
        
        return 0;
    }
    return -1;
}

int netMsgServer::callSetLasetStat(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("laserAttack") && reqJson["laserAttack"].IsBool())
    {
        algor->setLaserStat(reqJson["laserAttack"].GetBool());
    }
    return 0;
}

int netMsgServer::callTrackEccentricTarget(const rapidjson::Value &reqJson)
{
    if (reqJson.HasMember("xOffset") && reqJson["xOffset"].IsInt() &&
        reqJson.HasMember("yOffset") && reqJson["yOffset"].IsInt())
    {
        int xTrackOffset = reqJson["xOffset"].GetInt();
        int yTrackOffset = reqJson["yOffset"].GetInt();
        if(xTrackOffset < 120 || xTrackOffset > 1920 - 120 ||
           yTrackOffset < 120 || yTrackOffset > 512 - 120){
            ERR_PRT("error no area draw %d,%d\n",xTrackOffset,yTrackOffset);
            return -1;  
        }

        sysRunCfg.xTrackEccentric = xTrackOffset;
        sysRunCfg.yTrackEccentric = yTrackOffset;

        jsonConfTool<DevSysRunCfg>::DeserializeJson toJson = devCfgToJson;
        devCfgTool.saveCfg(sysRunCfg, toJson);
    }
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

/*录像功能*/
int netMsgServer::callVideoRecord(const rapidjson::Value &reqJson)
{
	if (reqJson.HasMember("videoRecordEn") && reqJson["videoRecordEn"].IsInt() &&
		reqJson.HasMember("videoType") && reqJson["videoType"].IsInt()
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
	printf("callVideoRecordStatus \n");
	if (sysRunCfg.h264Record || sysRunCfg.jpegRecord || sysRunCfg.yuvRecord) {
		sysMemAndRecordStatusReport(1);
	} else {
		sysMemAndRecordStatusReport(0);
	}

	return 0;
}

int netMsgServer::sysMemAndRecordStatusReport(int recordStatus)
{
    rapidjson::Document repJson;
    repJson.SetObject();

    repJson.AddMember("cmd", rapidjson::StringRef("videoRecordState"), repJson.GetAllocator());
    repJson.AddMember("id", 1, repJson.GetAllocator());

	uint64_t total_space = 0, free_space = 0, available_space = 0, use_space = 0;
	mVideoRecord->GetSysMemInfo(total_space, free_space, available_space, use_space);

    rapidjson::Value extParam(rapidjson::Type::kObjectType);
	extParam.AddMember("sysBoard", 1, repJson.GetAllocator());
    extParam.AddMember("recordState", recordStatus, repJson.GetAllocator());
    extParam.AddMember("memorySize", total_space, repJson.GetAllocator());
	extParam.AddMember("memoryUsed", use_space, repJson.GetAllocator());


    repJson.AddMember("param", extParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    const char * repStr = buffer.GetString();

    // 向上汇报系统状态
    int ret =ioNode[2].ioWrite(&ioNode[2],repStr,buffer.GetSize());
    if (ret <= 0)
    {
        ERR_PRT("error send sys report status\n");
    }

	return 0;
}

int netMsgServer::daemon()
{
    AlgorResult objArr = {};
    if (condVar.conditionWait(std::chrono::milliseconds(500),objArr) == 0)
    {
        // 目标丢失，关闭精跟，等待100ms刷新坐标，重新启动。
        if(objArr.nums <= 0){
            stopTrack();

            INFO_PRT("Target lost, stop track and wait for restart start\n");  
            //std::this_thread::sleep_for(std::chrono::milliseconds(100));
            //startTrack();

            return 0;
        }

        osd_detect_update(objArr);

        report(objArr.rect[0]);
    }
    
    boardStatus.targetPos = objArr.rect[0];

    return 0;
}


int netMsgServer::sysStatusReport(){
    
    usleep(30*1000);

	if (mVideoRecord->CheckSysMemState(SYS_MEM_RESERVE_SIZE) < 0) {
		mVideoRecord->StopVideoRecord();
		sysMemAndRecordStatusReport(0);
	}

    rapidjson::Document repJson;
    repJson.SetObject();

    repJson.AddMember("cmd", rapidjson::StringRef("trackBoardStatus"), repJson.GetAllocator());
    repJson.AddMember("id", 1, repJson.GetAllocator());

    rapidjson::Value extParam(rapidjson::Type::kObjectType);
    extParam.AddMember("IsTrack", (algor)?algor->algorIsRunning():false, repJson.GetAllocator());
    extParam.AddMember("x", boardStatus.targetPos.x, repJson.GetAllocator());
    extParam.AddMember("y", boardStatus.targetPos.y, repJson.GetAllocator());
    extParam.AddMember("w", boardStatus.targetPos.w, repJson.GetAllocator());
    extParam.AddMember("h", boardStatus.targetPos.h, repJson.GetAllocator());

    repJson.AddMember("param", extParam, repJson.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    repJson.Accept(writer);

    const char * repStr = buffer.GetString();

    // 向上汇报系统状态
    ioNode[2].ioWrite(&ioNode[2],repStr,buffer.GetSize());
    return  0;
}
