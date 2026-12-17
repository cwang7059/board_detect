#ifndef __CAPTURE_INIT_H__
#define __CAPTURE_INIT_H__
#include "hi_comm_video.h"
#include "algorBase.h"
#include "mlog4cplus.h"

#define JPEG_QFACTOR 99  //1-99(99 max qfactor)
#define VPSS_GRP_ID_HK 0
#define VPSS_GRP_CHN_ALGOR  2
#define VPSS_GRP_CHN_RTSP   3

#define VI_PIPE_HK 	0
#define VI_CHN_HK 	0
#define VENC_H264_RTSP_CHN 0
#define VENC_H264_FILE_CHN 1
#define VENC_JPEG_FILE_CHN 2

#define IMAGE_HK_VIS_WIDTH 1920
#define IMAGE_HK_VIS_HEIGHT 512

#define VIS_FRAMERETE   30

int catpure_init();
int capture_destory();
void pts_sync_systime();

int venc_rtsp_stream_init(int vencChn);
int venc_rtsp_stream_off(int vencChn);
int venc_rtsp_read_frame(unsigned long *pts, unsigned char *frame, unsigned int maxSize, int vencChn);

int start_stream(int frame_type);
int stop_stream();
void enable_osd_detect(bool enable);
void set_osd_draw_threshold(int threshold);
void set_gray_compress_cfg(bool adFlag,double lowThr,int highThr);


void osd_detect_update(AlgorResult& obj);
void hisi_sys_release(int sig);

#endif