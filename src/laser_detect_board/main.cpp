#include <unistd.h>

#include "serial_common.h"
#include "netComm.h"
#include "capture_init.h"
#include "liveMediaStream.h"
#include "msgServer.h"
#include "mlog4cplus.h"
#include "mlog.h"
#include <sched.h>

#define MAIN_VERSION    "ver.2.1.2.5"       // 主程序版本号
#define ALGOR_VERSION   "ver.2.1.1.3"       // 算法部分版本号

int main(void){

    log4cplus::Initializer initializer;
    log4cplus_cfg_init();

    INFO_PRT("**************************MAIN_VERSION %s**********************************\n",MAIN_VERSION);
    INFO_PRT("**************************ALGOR_VERSION %s**********************************\n",ALGOR_VERSION);


    signal(SIGINT, hisi_sys_release);
    signal(SIGTERM, hisi_sys_release);

    catpure_init();

    venc_rtsp_stream_init(0);

    netMsgServer server;
    int ret = server.serverInit();
    if(ret < 0){
        ERR_PRT("serverInit \n");
        
    }
    
    rtsp_server_init();
    
    while(1){
        sleep(5);
    }
    
    return 0;
}