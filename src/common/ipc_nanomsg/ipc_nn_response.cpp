#include "ipc_nn_response.h"
#include "nanomsg/nn.h"
#include "nanomsg/reqrep.h"
#include "common.h"

#include <future>


IPC_RESPONSE::IPC_RESPONSE(const char* repUrl):
    thr_run_flag(false),rep_fd(-1),
    url(repUrl),thr_listen(nullptr)
{
    
}

IPC_RESPONSE::~IPC_RESPONSE()
{
    if(thr_listen){
        thr_run_flag = false;
        thr_listen->join();
        delete thr_listen;
        thr_listen = nullptr;
    }
}

int IPC_RESPONSE::create()
{            
    rep_fd = nn_socket(AF_SP,NN_REP);
    if(rep_fd < 0){
        ERR_PRT("error create ipc socket %d\n",rep_fd);
        return rep_fd;
    }

    int ret = nn_bind(rep_fd,url.c_str());
    if(ret < 0){
        ERR_PRT("error nn_bind %d\n",ret);
        return -1;
    }

    thr_run_flag = true;
    //thr_listen = new std::thread([&](){this->operator()();});
    thr_listen = new std::thread(std::mem_fn(&IPC_RESPONSE::run),this);

    return 0;
}

int IPC_RESPONSE::close()
{
    if(thr_run_flag){
        thr_run_flag = false;
        thr_listen->join();
        delete thr_listen;
        thr_listen = nullptr;
    
        nn_close(rep_fd);
        rep_fd = -1;
    }

    return 0;
}

void IPC_RESPONSE::run(){
    int reqStrLength = 0;
    char* reqStr = nullptr;
    
    while(thr_run_flag){
        nn_pollfd pollset = {};
        pollset.fd = rep_fd;
        pollset.events = NN_POLLIN;

        int ret = nn_poll(&pollset,1,1000);
        if(ret == 0){
            continue;
        }else if(ret > 0){
            reqStrLength = nn_recv(rep_fd,&reqStr,NN_MSG,0);
            if(reqStrLength > 0){
                INFO_PRT("nn_recv %d\n",reqStrLength);
                std::string retStr;
                recv_require(reqStr,reqStrLength,retStr);
                INFO_PRT("\n");
                nn_send(rep_fd,retStr.c_str(),retStr.size(),0);
                INFO_PRT("\n");
            }else{
                ERR_PRT("NN_POLLIN but recv size <= 0\n");
            }
        }else{
            ERR_PRT("nn_poll error %d\n",ret);
        }
    }
}












