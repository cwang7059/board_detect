#include "ipc_nn_pub.h"
#include "nanomsg/nn.h"
#include "nanomsg/pubsub.h"
#include "common.h"

IPC_PUBLIC::IPC_PUBLIC(std::string pubUrl):
    pub_fd(-1),url(pubUrl)
{

}

IPC_PUBLIC::~IPC_PUBLIC()
{
    this->close();
}

IPC_PUBLIC *IPC_PUBLIC::createInstance(const char *url)
{
    return new IPC_PUBLIC(url);
}

int IPC_PUBLIC::create()
{
    int ret = nn_socket(AF_SP,NN_PUB);
    if(ret < 0){
        ERR_PRT("errro nn_socket %d\n",ret);
        return -1;
    }
    pub_fd = ret;

    ret = nn_bind(pub_fd,url.c_str());
    if(ret < 0){
        nn_close(pub_fd);
        pub_fd = -1;
        return -1;
    }

    return 0;
}

int IPC_PUBLIC::close()
{
    if(pub_fd >= 0){
        nn_close(pub_fd);
        pub_fd = -1;
    }

    return 0;
}

int IPC_PUBLIC::publicMsg(const char *msg, int length)
{
    if (pub_fd >= 0 && msg && length > 0)
    {
        return nn_send(pub_fd,msg,length,0);
    }

    return 0;
}
