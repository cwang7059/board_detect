#ifndef _LIVE_MEDIA_STREAM_H_
#define _LIVE_MEDIA_STREAM_H_
#include "xop/media.h"

class hisiH264Stream {
public:
    hisiH264Stream(int vencChn);
    ~hisiH264Stream();

    virtual int readFrame(char* inBuf,uint32_t inBufSize,uint64_t* pts,int *frame_type);
   
    virtual void reqIDRFrame();

    int readStreamCheckAsFile(char* inBuf,int inBufSize);

protected:
    int chn;
};

int rtsp_server_init();

#endif