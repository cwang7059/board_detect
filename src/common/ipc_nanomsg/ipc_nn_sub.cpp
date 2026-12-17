#include "ipc_nn_sub.h"
#include "nanomsg/nn.h"
#include "nanomsg/pubsub.h"
#include "common.h"


ipc_nn_sub::ipc_nn_sub(std::string subUrl):
    run_flag(false),sub_fd(-1),url(subUrl),thr_submsg(nullptr)
{

}

ipc_nn_sub::~ipc_nn_sub()
{
    this->close();
}

int ipc_nn_sub::create()
{
    int ret = nn_socket(AF_SP,NN_SUB);
    if(ret < 0){
        ERR_PRT("error nn_socket %d\n",ret);
        return -1;
    }
    sub_fd = ret;

    ret = nn_bind(sub_fd,url.c_str());
    if(ret < 0){
        nn_close(sub_fd);
        ERR_PRT("error nn_bind %d\n",ret);
        return -1;
    }

    run_flag = true;
    thr_submsg = new std::thread(std::mem_fn(&ipc_nn_sub::run),this);

    return 0;
}

int ipc_nn_sub::close()
{
    if(sub_fd > 0){
        if(run_flag){
            run_flag = false;
            thr_submsg->join();
            delete thr_submsg;
            thr_submsg = nullptr;
        }

        nn_close(sub_fd);
        sub_fd = -1;
    }

    return 0;
}

int ipc_nn_sub::subMessage(const char *topic, int length)
{
    if (sub_fd > 0 && nn_setsockopt(sub_fd, NN_SUB, NN_SUB_SUBSCRIBE, topic, length) >= 0)
    {
        return 0;   
    }

    ERR_PRT("error set topic %s\n",topic);
    return -1;
}

int ipc_nn_sub::run()
{
    while (run_flag)
    {
        nn_pollfd pollset = {};
        pollset.fd = sub_fd;
        pollset.events = NN_POLLIN;

        int ret = nn_poll(&pollset,1,1000);
        if(ret == 0){
            continue;
        }else if(ret > 0){
            char *reqStr = nullptr;
            int reqStrLength = nn_recv(sub_fd,&reqStr,NN_MSG,0);
            if(reqStrLength > 0){
                INFO_PRT("nn_recv %d\n",reqStrLength);
                std::string retStr;
                message_recv(reqStr,reqStrLength);
                INFO_PRT("\n");
            }else{
                ERR_PRT("NN_POLLIN but recv size <= 0\n");
            }
        }else{
            ERR_PRT("nn_poll error %d\n",ret);
        }
    }
    
    return 0;
}
