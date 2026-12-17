#include "imgAlgorManager.h"
#include "mycommon.h"
#include "capture_init.h"
#include "capture_comm.h"
#include "sample_comm.h"
#include "asyncBase.h"
#include <unistd.h>

imgAlgorManager::imgAlgorManager(int hiGrp, int hiChn, notifyCond<AlgorObjectArray> &cond) : 
	grp(hiGrp), 
	chn(hiChn), 
	nc(cond), 
	addRunCfg(false),
	pThr(nullptr),
    m_detectTack(nullptr),
	m_rtTrack(false)
{
    memset(&sensorInfo,0,sizeof(sensorInfo));
}

int imgAlgorManager::algorRunCfg(DetectRect* rect)
{   

    return -1;
}

int imgAlgorManager::algorRunCfg(AlgorObjectArray *algorObjectArray)
{
    std::lock_guard<std::mutex>    lock(mutex_status);
    addRunCfg = true;
    if (algorObjectArray)
    {
        addObj = *algorObjectArray;
    }
    else
    {
        addObj.trackMode = ALGOR_START_SEARCH_MODE;
    }
    return 0;
}

imgAlgorManager::~imgAlgorManager()
{
}

int imgAlgorManager::managerInit()
{
    std::lock_guard<std::mutex>    lock(mutex_status);
    if(pThr.get() != nullptr && pThr->isRunning() == true)
        return 0;

    // vpss chn 设置
    int ret = vpssChn_set(grp,chn,PIC_1920_1440,1);
    if(ret < 0){
        ERR_PRT("error vpssChn_set  %d\n",ret);
        return ret;
    }

    dfFilter.reset(new DFManager(VPSS_GRP_ID_HK,VPSS_GRP_CHN_FILTER));

    ret = dfFilter->init();
    if(ret < 0){
        ERR_PRT("error dfFilter  init %d\n",ret);
        return ret;
    }

    //INFO_PRT("algor %s vers %s start init\n",skyDetect.Algorithm_Name(),skyDetect.Algorithm_Version());

    return 0;
}


int imgAlgorManager::runImgAlgorProc()
{
    std::lock_guard<std::mutex>    lock(mutex_status);
    if(m_detectTack == nullptr){
        m_detectTack = new DETECTTRACK;
    }
    if(pThr == nullptr)
        pThr.reset(new ThreadHelper(std::bind(&imgAlgorManager::algorProc, this, grp, chn),false,{2,3}));
    return 0;
}

int imgAlgorManager::stopImgAlgorProc()
{
    std::lock_guard<std::mutex>    lock(mutex_status);
    if (pThr != nullptr)
    {
        pThr->thrstop();
        pThr.reset();
    }

    // if(m_detectTack){
    //     delete m_detectTack;
    //     m_detectTack = nullptr;
    // }

	m_rtTrack = false;
    return 0;
}



int imgAlgorManager::algorProc(int grp, int chn)
{

	VIDEO_FRAME_INFO_S video_frame = {};
	int ret = vpssChn_frame_get(grp, chn, &video_frame, 1000);
	if (ret < 0)
	{
		ERR_PRT("error vpssChn_frame_get\n");
        sleep(1);
		return 0;
	}

	AlgorObjectArray objDetect = {};
    objDetect.lose = false;
    objDetect.trackMode = ALGOR_START_SEARCH_MODE;


	uint8_t *u8data = (uint8_t *)video_frame.stVFrame.u64VirAddr[0];

	cv::Mat cvMono(video_frame.stVFrame.u32Height, video_frame.stVFrame.u32Width, CV_8UC1, u8data);

    std::vector<cv::Rect> outRects;
	cv::Rect inRect;
    inRect.x = addObj.rect[0].x;
    inRect.y = addObj.rect[0].y;
    inRect.width = addObj.rect[0].w;
    inRect.height = addObj.rect[0].h;

	
	int flag = addObj.trackMode;
	if (m_rtTrack) {
		flag = ALGOR_TRACKING_MODE;
	}
  

    // 增加线程检测，区域分割
    bool triggerFlag = false;
    std::vector<std::vector<cv::Point>> filterVec;
    if (flag == 2)
    {
        if (val.valid() == false)
        {
            triggerFlag = true;
            val = std::async(std::launch::async, std::bind(&DFManager::detectFilterTask, dfFilter.get(), video_frame.stVFrame.u64PTS));
        }

        auto dStat = val.wait_for(std::chrono::milliseconds(0));
        if (dStat == std::future_status::ready)
        {
            filterVec = val.get();
        }
    }

    // flag = 0,开启搜索。  flag = 1 点选模式，发现目标后需要将flag设置为2，转为跟踪状态
	//int algRet = m_detectTack->WarningMode(cvMono, inRect, outRects, flag,sensorInfo);
    int algRet = m_detectTack->AutoMode(cvMono, inRect, outRects, filterVec,flag,sensorInfo,triggerFlag);
	if (algRet == 0 && flag == ALGOR_CLICK_SELECT_MODE) {
        //std::cout<<"inRect::"<<inRect<<std::endl;
		m_rtTrack = true;
	} else if (algRet == 0 && flag == ALGOR_TRACKING_MODE) {
        objDetect.trackMode = ALGOR_TRACKING_MODE;
    } else if (algRet == -1) {
		addObj.trackMode = ALGOR_START_SEARCH_MODE;
		m_rtTrack = false;
		//跟踪目标丢失
        if(flag == 2)
            objDetect.lose = true;
	}
    
    

	objDetect.nums = outRects.size();
	int i = 0;
	for (auto & outRect : outRects) {
		objDetect.rect[i].x = outRect.x;
		objDetect.rect[i].y = outRect.y;
		objDetect.rect[i].w = outRect.width;
		objDetect.rect[i].h = outRect.height;
		objDetect.rect[i].id = i;
		i++;
	}

	objDetect.pts = video_frame.stVFrame.u64PTS;

	// for(int i(0);i<objDetect.nums;i++){
	// 	INFO_PRT("x %d,y %d,w %d, h %d\n",objDetect.rect[i].x,objDetect.rect[i].y,objDetect.rect[i].w,objDetect.rect[i].h);
	// }

	nc.conditionPub(objDetect);

	ret = vpssChn_frame_release(grp, chn, &video_frame);
	if (ret < 0)
	{
		ERR_PRT("error vpssChn_frame_release\n");
	}

    return 0;
}


void imgAlgorManager::updateSensorInfo(void* data,int size)
{
    if(data == nullptr || size != sizeof(float)*2)
        return;

    float *p = (float *)data;

    sensorInfo[0] = p[0];
    sensorInfo[1] = p[1];
}
