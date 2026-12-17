#ifndef _IMG_ALGOR_MANAGER_H_
#define _IMG_ALGOR_MANAGER_H_
#include <memory>
#include "asyncBase.h"
#include "algorBase.h"
#include "kcftracker.h"
#include "netBase.h"






class imgAlgorManager{
public:
    imgAlgorManager(int hiGrp,int hiChn,notifyCond<AlgorResult>& cond);
    ~imgAlgorManager();

    int managerInit();

    // format的值为海思的PIXEL_FORMAT_E的枚举
//    void doProcess(uint8_t *img, int w, int h, int format,AlgorObjectArray* objOut);

    int imgAlgorCfg(DetectRect* rect);
    int runImgAlgorProc();
    int stopImgAlgorProc();
    bool algorIsRunning(){return (bool)(pThr != nullptr);}

    void updateSensorInfo(void* data,int size);

    void setLaserStat(bool enable){
        INFO_PRT("set laser stat %d \n",enable);
        objIN.isLaserAttack = enable;
    }
protected:
    int algorProc(int grp,int chn);
    
private:
    int grp;
    int chn;

    bool                            initFlag;
    DetectRect                      initRect;
    std::unique_ptr<ThreadHelper>   pThr;
    notifyCond<AlgorResult>&         nc;

    KCFTracker                      *trackAlgor;

    AlgorObjectArray                objIN;
};

//void enableImgProcess(bool flag);
#endif