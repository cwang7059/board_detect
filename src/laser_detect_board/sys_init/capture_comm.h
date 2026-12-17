#ifndef _CAPTURE_COMM_H_
#define _CAPTURE_COMM_H_
#include "sample_comm.h"

#define JPEG_QFACTOR 99  //1-99(99 max qfactor)
#define VPSS_GRP_ID_HK 0
#define VPSS_GRP_CHN_FILTER 1
#define VPSS_GRP_CHN_ALGOR  2
#define VPSS_GRP_CHN_RTSP   3

#define VI_PIPE_HK 	0
#define VI_CHN_HK 	0
#define VENC_H264_RTSP_CHN 0
#define VENC_H264_FILE_CHN 1
#define VENC_JPEG_FILE_CHN 2

#define IMAGE_HK_VIS_WIDTH 2048
#define IMAGE_HK_VIS_HEIGHT 2048

#define VIS_FRAMERETE   50

int vpssChn_set(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,PIC_SIZE_E pic_size, int depth);
int vpssChn_frame_get(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,VIDEO_FRAME_INFO_S* frame,int timeout);
int vpssChn_frame_release(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,VIDEO_FRAME_INFO_S* frame);

#endif