#ifndef _IMG_ALGOR_MANAGER_H_
#define _IMG_ALGOR_MANAGER_H_
#include <memory>
#include <vector>
#include <mutex>
#include <future>
#include "algorBase.h"

#include "detectTrack.h"
#include "track.h"

#include "netBase.h"
#include "detectFilterManager.h"

//粗跟算法运行图像检测模式
typedef enum {
    ALGOR_START_SEARCH_MODE   = 0,    //开始搜索
    ALGOR_CLICK_SELECT_MODE   = 1,    //点选模式
    ALGOR_TRACKING_MODE       = 2     //跟踪模式
}DetectAlgTrackMode;



class imgAlgorManager:public cmdParser{
public:
    imgAlgorManager(int hiGrp,int hiChn,notifyCond<AlgorObjectArray>& cond);
    ~imgAlgorManager();

    int managerInit();
    int algorRunCfg(DetectRect* rect);
	int algorRunCfg(AlgorObjectArray *algorObjectArray);
    int runImgAlgorProc();
    int stopImgAlgorProc();
    bool algorIsRunning()
    {
        std::lock_guard<std::mutex>    lock(mutex_status);
        return (pThr == nullptr) ? false : true;
    }
    void setLaserStat(bool enbale){
        laserEnable = enbale;
    }
    void updateSensorInfo(void* data,int size);
public:
    virtual int protocalParse(int fd,const char* ,int ,std::string&) {return 0;}
    virtual std::string protocalSerial(const char* data,int length ) { return std::string(data, length); }
protected:
    int algorProc(int grp,int chn);


private:

    int grp;
    int chn;

    notifyCond<AlgorObjectArray>& nc;
    
    std::unique_ptr<ThreadHelper> pThr;
	DETECTTRACK*     m_detectTack;

    std::atomic_bool addRunCfg;
    AlgorObjectArray addObj;
	bool m_rtTrack;
    float       sensorInfo[2];
    std::mutex          mutex_status;

    // 增加辅助区域检测

    std::unique_ptr<DFManager> dfFilter;
    std::future<std::vector<std::vector<cv::Point>>> val;
    bool            laserEnable;                
};

#endif
