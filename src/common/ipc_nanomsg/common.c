#include "common.h"
#include "rxkmsg.h"
#include <stdarg.h>

void* handle_syslog_cli = NULL;
int syslog_init(){
    if(!handle_syslog_cli){
        handle_syslog_cli = rxk_req_url(SYSLOG_SERVER_URL);
        if(handle_syslog_cli == NULL){
            INFO_PRT("error can't connect syslog server\n");
            return -1;
        }
    }

    return -1;
}

int syslog_destory(){
    if(handle_syslog_cli){
        rxk_req_close(&handle_syslog_cli);
        handle_syslog_cli = NULL;
        return 0;
    }

    return -1;
}

void syslog_log_2server(char* log_buffer,int log_size){
    if(handle_syslog_cli){
        rxk_req_send(handle_syslog_cli,log_buffer,log_size);
        // 不确定是否还要接收返回
    }
}
