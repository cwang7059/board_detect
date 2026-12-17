#ifndef _DETECT_FILTER_MANAGER_H_
#define _DETECT_FILTER_MANAGER_H_
#include "CloudObjectDetector.h"
#include "asyncBase.h"
#include "hi_type.h"

class imgAlgorManager;
class DFManager{
public:
    DFManager(int grp,int chn);

    ~DFManager();
    
    int init();
    std::vector<std::vector<cv::Point>> detectFilterTask(HI_U64 pts);
private:
    int vgrp,vchn;
    int errorCode;
    CloudObjectDetector m_detectFilter;
};


#endif