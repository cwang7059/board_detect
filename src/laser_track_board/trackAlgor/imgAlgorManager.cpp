#include "imgAlgorManager.h"
#include "mlog4cplus.h"
#include "capture_init.h"
#include "capture_comm.h"
#include "sample_comm.h"
#include "asyncBase.h"

imgAlgorManager::imgAlgorManager(int hiGrp,int hiChn,notifyCond<AlgorResult>& cond):
    grp(hiGrp),chn(hiChn),initFlag(false),pThr(nullptr),nc(cond)
{
    trackAlgor = new KCFTracker(false,false,true,false);
    memset(&objIN,0,sizeof(objIN));
    objIN.isLaserAttack = false;
}

imgAlgorManager::~imgAlgorManager()
{
    INFO_PRT("imgAlgorManager::~imgAlgorManager\n");
//    pThr.reset();
}

int imgAlgorManager::managerInit()
{
    // vpss chn 设置
    int ret = vpssChn_set(grp,chn,PIC_1920_512,1);
    if(ret < 0){
        ERR_PRT("error vpssChn_set  %d\n",ret);
        return ret;
    }



    return 0;
}

int imgAlgorManager::imgAlgorCfg(DetectRect *rect)
{
    // todo 传入算法的参数
    if (pThr == nullptr)
    {
        initFlag = true;
        initRect = *rect;
    }
    else
    {
        ERR_PRT("error is tracking,can't init target\n");
    }

    return 0;
}

void imgAlgorManager::updateSensorInfo(void* data,int size)
{
    if(data == nullptr || size != sizeof(float)*4)
        return;

    float* info = (float*)data;
    objIN.TAz = info[0];
    objIN.TEi = info[1];
    objIN.miroX = info[2];
    objIN.miroY = info[3];
}

int imgAlgorManager::runImgAlgorProc()
{
    if(pThr == nullptr)
        pThr.reset(new ThreadHelper(std::bind(&imgAlgorManager::algorProc,this,grp,chn),false,{2,3}));
    return 0;
}

int imgAlgorManager::stopImgAlgorProc()
{

    if (pThr != nullptr)
    {
        pThr.reset(nullptr);
        // 结束跟踪，发送0，0坐标
        // AlgorResult result = {};
        // nc.conditionPub(result);
    }
    return 0;
}

int imgAlgorManager::algorProc(int grp, int chn)
{   
    VIDEO_FRAME_INFO_S video_frame = {};
    int ret = vpssChn_frame_get(grp,chn,&video_frame,1000);
    if(ret < 0){
        ERR_PRT("error vpssChn_frame_get\n");
        return 0;
    }

    AlgorObjectArray objDetect;
    struct FrameInfo frame;

    // yuv400 YYYYYYYYYYYYYY

    uint8_t* u8data = (uint8_t*)video_frame.stVFrame.u64VirAddr[0];
    cv::Mat cvMono(video_frame.stVFrame.u32Height,video_frame.stVFrame.u32Width,CV_8UC1,u8data);
 
    frame.img = cvMono;
    if (initFlag == false)
    {
    //    TIMEUSEHelper help;
        ret = trackAlgor->Algorithm_DoProcess_mode(&frame, &objIN, &objDetect,1);
    }
    else
    {
        // DetectRect realPos = {};
        // // realPos.x = initRect.x*2/1.79-40;
        // // realPos.y = initRect.y*2/2.43-40;
        // realPos.x = initRect.x;
        // realPos.y = initRect.y;
        // realPos.w = initRect.w;
        // realPos.h = initRect.h;

        

        objIN.rec.x = initRect.x;
        objIN.rec.y = initRect.y;
        objIN.rec.width = initRect.w;
        objIN.rec.height = initRect.h;

        initFlag = false;
        ret = trackAlgor->Algorithm_DoProcess_mode(&frame, &objIN, &objDetect,0);  
    }

    if(ret < 0){ 
        ERR_PRT("track algor error \n");
        initFlag = true;

        // 利用跟踪目标丢失状态上报算法异常退出
        AlgorResult result;
        result.nums = 0;
        nc.conditionPub(result);

        ret = vpssChn_frame_release(grp, chn, &video_frame);
        if (ret < 0)
        {
            ERR_PRT("error vpssChn_frame_release\n");
        }
        
        return -1;
    }

    if (objDetect.lose == false)
    {
        AlgorResult result;
        result.rect[0].x = objDetect.rec.x;
        result.rect[0].y = objDetect.rec.y;
        result.rect[0].w = objDetect.rec.width;
        result.rect[0].h = objDetect.rec.height;
        result.pts = video_frame.stVFrame.u64PTS;
        result.nums = 1;
        nc.conditionPub(result);
    //    INFO_PRT("x %d y %d w %d h %d\n",result.rect[0].x,result.rect[0].y,result.rect[0].w,result.rect[0].h);
    }

    ret = vpssChn_frame_release(grp, chn, &video_frame);
    if (ret < 0)
    {
        ERR_PRT("error vpssChn_frame_release\n");
    }

    return 0;
}




