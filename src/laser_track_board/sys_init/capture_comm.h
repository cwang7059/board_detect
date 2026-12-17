#ifndef _CAPTURE_COMM_H_
#define _CAPTURE_COMM_H_
#include "sample_comm.h"


int vpssChn_set(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,PIC_SIZE_E pic_size, int depth);
int vpssChn_frame_get(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,VIDEO_FRAME_INFO_S* frame,int timeout);
int vpssChn_frame_release(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,VIDEO_FRAME_INFO_S* frame);

#endif