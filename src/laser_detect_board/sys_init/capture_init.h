#ifndef __CAPTURE_INIT_H__
#define __CAPTURE_INIT_H__
#define VI_DEV_NUMS 2
#include "hi_comm_video.h"
#include "algorBase.h"

int catpure_init();
int capture_destory();
void pts_sync_systime();

int venc_rtsp_stream_init(int vencChn);
int venc_rtsp_stream_off(int vencChn);
int venc_rtsp_read_frame(unsigned long *pts, unsigned char *frame, unsigned int maxSize, int vencChn);


void hisi_sys_release(int sig);

void osd_detect_update(AlgorObjectArray& obj);


#endif
