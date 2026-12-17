#ifndef _MSG_SERVER_H_
#define _MSG_SERVER_H_

#include "imgAlgorManager.h"
#include "serial_common.h"
#include "../rapidjson/document.h"
#include "mirrorPID.h"
#include "sysRunCfg.h"
#include "videoRecord.h"

#include <memory>


struct trackBoardStatus{
//    bool            isTracking;
    DetectRect      targetPos;
};

class netMsgServer:public cmdParser{
public:
    netMsgServer();
    virtual ~netMsgServer();
    virtual int protocalParse(int fd,const char* ,int ,std::string&) override;

    int serverInit();
    int serverClose();

    int report(DetectRect& rect);

private:
    int daemon();
    int mirrorPID(int xPos,int yPos,int& mx,int& my,int frameCnt);
    int cmdParse(const char* data,int length,std::string &repStr);
    int sumCheck(uint8_t* data,int length);
    int mirrorReturnToZero();
    int stopTrack();
    int startTrack();
    int sysStatusReport();
    int mirrorPIDInit();
    int lensFocusParse(char* data,int length);

// 通信控制接口
typedef std::function<int(rapidjson::Value&)> cmdCall;
    std::map<std::string,cmdCall>       jsonCall;

    int callStartTrack(const rapidjson::Value& reqJson);
    int callStopTrack(const rapidjson::Value& reqJson);
    int callCorrectOffset(const rapidjson::Value& reqJson);
    int callTargetPos(const rapidjson::Value& reqJson);
    int callSetSystime(const rapidjson::Value& reqJson);
    int callSetLasetStat(const rapidjson::Value& reqJson);
	int callVideoRecord(const rapidjson::Value &reqJson);
	int callVideoRecordStatus(const rapidjson::Value &reqJson);
    int callTrackEccentricTarget(const rapidjson::Value &reqJson);

	int sysMemAndRecordStatusReport(int recordStatus);
private:

    bool quitFlag;
    notifyCond<AlgorResult> condVar;
               
private:
    int                                 trackCnt;           // 统计粗精跟目标稳定闭环帧数              
    std::unique_ptr<imgAlgorManager>    algor;
    std::unique_ptr<ThreadHelper>       thrRecvMsg;
    std::unique_ptr<ThreadHelper>       thrSysStatus;

	std::unique_ptr<VideoRecord>       	mVideoRecord;

    // 粗跟到精跟目标偏移设定
    uint16_t                            compensateX;
    uint16_t                            compensateY;
    int                                 detectLoseCnt;

    DetectRect                          targetPos;

    struct trackBoardStatus             boardStatus;

    // 摆镜控制器
    CONTROLLER_LEADLAG                  mirrorCtller_x,mirrorCtller_y;

    jsonConfTool<DevSysRunCfg>          devCfgTool;
    jsonConfTool<DevSysRunCfg>          onvifCfgTool;

    // 摆镜当前位置信息
    float                               miroXAngle,miroYAngle;
};

#endif