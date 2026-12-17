#ifndef __COMMON_H__
#define __COMMON_H__

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include <stdio.h>
#include <sys/types.h>
#include <stdarg.h>

int syslog_init();
int syslog_destory();
void syslog_log_2server(char* log_buffer,int log_size);


#define LOG_PRT(level, format, ...) \
{\
    do {\
            char log_buffer[2048] = {};\
            int log_size = snprintf(log_buffer,sizeof(log_buffer) - 1,\
                                    "%s[%s:%s_%d]:" format, level, __NOTDIR_FILE__,__FUNCTION__, __LINE__,##__VA_ARGS__);\
			printf("%s",log_buffer);\
            syslog_log_2server(log_buffer,log_size);\
    }while(0);\
}

#define DEBUG_PRT(format, ...)  LOG_PRT("DEBUG", format, ##__VA_ARGS__)
#define INFO_PRT(format, ...)   LOG_PRT("INFO", format, ##__VA_ARGS__)
#define ERR_PRT(format, ...)    LOG_PRT("ERROR", format, ##__VA_ARGS__)


#define SYSLOG_SERVER_URL 	"tcp://127.0.0.1:14267"
#define NODE_ROUTER_PUB 	"tcp://127.0.0.1:20037"
#define NODE_ROUTER_REP 	"tcp://127.0.0.1:20038"


typedef enum DEV_ID{
	DEV_ROUTER = 0,
	DEV_CAPTURE,

	DEV_BUTT,
}DEV_ID;

typedef struct DEV_DESC{
	int		mod_id;
//	char 	mod_name[32];
	char 	ipc_path_rep[32];
	char 	ipc_path_pub[32];
}DEV_DESC;

#define IPC_BUFFER_SIZE (2048)



/************************* protocol  router************************/
// 回复内容：指令（2Byte）
#define REQ_RES_SUCCESS 	0x0000

// router switch error


// video capture error
#define REQ_RES_STREAMON	0x7001	// 视频流已打开
#define REQ_RES_FAILED 		0x7FFF


 

//--------------router req
// 子设备模块注册
#define DEV_MOD_REGIST 		0x8000
#define DEV_MOD_UNREGIST 	0x8001
#define DEV_MOD_QUERY 		0x8002
//--------------end

//-------------router pub
#define ROUTER_PUB_DEVICE_UPGRADE 0x0100
//-------------end




#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif