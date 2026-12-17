#ifndef _MSG_SERVER_H_
#define _MSG_SERVER_H_

#include "serial_common.h"
#include "asyncBase.h"
#include "imgAlgorManager.h"
#include "sysRunCfg.h"
#include "commdef.h"
#include "timeTool.h"
#include "videoRecord.h"

#include <memory>
#include <queue>
#include <mutex>
#include <atomic>

typedef enum {
    ALG_NO_RUN_STATE            = 0,    //未运行
    ALG_RUNNING_SEARCH_STATE    = 1,    //目标搜索态
    ALG_TRACKING_STATE          = 2     //目标跟踪态
}AlgRunState;

typedef enum {
    WORK_MANUAL_SEARCH_MODE         = 0,    //手动搜索模式
    WORK_CILICK_SEARCH_MODE         = 1,    //点选搜索模式
    WORK_GUIDE_SEARCH_MODE          = 2,    //引导自动搜索模式
    WORK_AUTO_SEARCH_MODE           = 3     // 自动摆扫模式
}SysWorkMode;

class netMsgServer : public cmdParser
{
public:
    netMsgServer();
    virtual ~netMsgServer();
    virtual int protocalParse(int fd, const char *, int, std::string &) override;

    int serverInit();
    int serverClose();

    int report(AlgorObjectArray &rect);

private:
    int cmdParse(const char *data, int length, std::string &repStr);
    int sumCheck(uint8_t *data, int length);
    int daemon();
    int cmdToTurntable(int x, int y, int mode = 0x1,int flag = 1);
    int guideAndSearch();
    void checkGuideTarget(void* arg);
    int targetTrackAndReport(AlgorObjectArray &rect);
   
private:
    typedef std::function<int(rapidjson::Value &)> cmdCall;
    std::map<std::string, cmdCall> jsonCall;

    int callStartDetect(const rapidjson::Value &reqJson);
    int callStopDetect(const rapidjson::Value &reqJson);
    int callRoiDetect(const rapidjson::Value &reqJson);
    // 设备摆扫参数设置
    int callSetTurnTableParam(const rapidjson::Value &reqJson);
    int callStartAutoDetect(const rapidjson::Value &reqJson);
    int callStopAutoDetect(const rapidjson::Value &reqJson);
    int callCorrectOffset(const rapidjson::Value &reqJson);
    int callSetSystime(const rapidjson::Value &reqJson);
    int callTargetGuidance(const rapidjson::Value &reqJson);
    int callIngnoreTarget(const rapidjson::Value &reqJson);
    int callTurntableTrackLimit(const rapidjson::Value &reqJson);
    int callVideoRecord(const rapidjson::Value &reqJson);
	int callVideoRecordStatus(const rapidjson::Value &reqJson);
    int callSetLasetStat(const rapidjson::Value& reqJson);

    int sendSearchCmdToTurntable();
    int sendStopTrack();
    int sendStopDetect();
    int sysStatusReport();
    int sendTrackOffsetCorrect();
	int sysMemAndRecordStatusReport(int recordStatus);

private:
    // 算法运行状态 0 未运行 1 目标搜索态 2 跟踪态 
    std::atomic_int             algorStat;
    // 0 手动搜索 1 点选搜索  2 引导与自动搜索
    std::atomic_int             workMode;

    notifyCond<AlgorObjectArray>        condVar;
    notifyCond<void>                    guideCondVar;
    AlgorObjectArray                    m_objDetect;

    std::unique_ptr<imgAlgorManager>    algor;
    std::unique_ptr<ThreadHelper>       thrStatusReport;
    std::unique_ptr<ThreadHelper>       thrRecvMsg;
    std::unique_ptr<ThreadHelper>       thrAutoGuide;

	std::unique_ptr<VideoRecord>       	mVideoRecord;
	
    // 系统参数配置
    jsonConfTool<DevSysRunCfg>          devCfgTool;
    jsonConfTool<DevSysRunCfg>          onvifCfgTool;
    float                               Az,Ei;          // 记录转台当前位置
    float                               AzSave ,EiSave; // 记录摆扫状态下跳转位置

    std::mutex                          tgqMutex;
    std::queue<targetGuideCfg>          tgq;

    std::atomic_bool                    isGuideSerach;
    timerTool                           searchTimer;
    bool                                isScaning;
};

#endif