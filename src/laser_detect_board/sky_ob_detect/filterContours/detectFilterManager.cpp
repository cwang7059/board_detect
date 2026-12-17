#include "detectFilterManager.h"
#include "mycommon.h"
#include "capture_init.h"
#include "capture_comm.h"
#include "sample_comm.h"
#include "imgAlgorManager.h"
#include "pthread.h"

DFManager::DFManager(int grp, int chn):
    vgrp(grp),vchn(chn),errorCode(-1),
    m_detectFilter(errorCode)
{
}

DFManager::~DFManager()
{
}

int DFManager::init()
{

    // vpss chn 设置
    int ret = vpssChn_set(vgrp,vchn,PIC_1920_1440,1);
    if(ret < 0){
        ERR_PRT("error vpssChn_set  %d\n",ret);
        return ret;
    }

    return 0;
}

std::vector<std::vector<cv::Point>> DFManager::detectFilterTask(HI_U64 pts)
{
    cpu_set_t cpu_set;
    CPU_ZERO(&cpu_set);
    CPU_SET(0,&cpu_set);
    CPU_SET(1,&cpu_set);
    int ret = pthread_setaffinity_np(pthread_self(),sizeof(cpu_set),&cpu_set);
    if(ret == -1){
        ERR_PRT("set run core id\n");
    }

    std::vector<std::vector<cv::Point>> rects;
    VIDEO_FRAME_INFO_S video_frame = {};
    ret = vpssChn_frame_get(vgrp, vchn, &video_frame, 1000);
    if (ret < 0)
    {
        ERR_PRT("error vpssChn_frame_get\n");
        return rects;
    }

    while (pts < video_frame.stVFrame.u64PTS)
    {
        ret = vpssChn_frame_release(vgrp, vchn, &video_frame);
        if (ret != HI_SUCCESS)
        {
            ERR_PRT("error vpssChn_frame_release %x\n", ret);
            return rects;
        }

        ret = vpssChn_frame_get(vgrp, vchn, &video_frame, 1000);
        if (ret < 0)
        {
            ERR_PRT("error vpssChn_frame_get\n");
            return rects;
        }
    }

    INFO_PRT("filter pts %ld,target pts %ld\n", video_frame.stVFrame.u64PTS, pts);
    if (pts == video_frame.stVFrame.u64PTS)
    {
        uint8_t *u8data = (uint8_t *)video_frame.stVFrame.u64VirAddr[0];
        cv::Mat cvMono(video_frame.stVFrame.u32Height, video_frame.stVFrame.u32Width, CV_8UC1, u8data);

        
        m_detectFilter.detectObjects(cvMono, rects);
    }

    ret = vpssChn_frame_release(vgrp, vchn, &video_frame);
    if (ret != HI_SUCCESS)
    {
        ERR_PRT("error vpssChn_frame_release %x\n", ret);
    }

    return rects;
}
