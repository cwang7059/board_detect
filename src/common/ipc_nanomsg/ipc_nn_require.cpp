#include "ipc_nn_require.h"

#include "nanomsg/nn.h"
#include "nanomsg/reqrep.h"
#include "common.h"
/*create
IPC_REQUIRE 相关接口
*/

IPC_REQUIRE::IPC_REQUIRE():
    req_fd(-1)
{

}

IPC_REQUIRE::~IPC_REQUIRE()
{
    this->close();
}

int IPC_REQUIRE::connect(std::string repUrl)
{
    url = repUrl;

    req_fd = nn_socket(AF_SP,NN_REQ);
    if(req_fd < 0){
        ERR_PRT("error nn_socket\n");
        return -1;
    }

    int ret = nn_connect(req_fd,repUrl.c_str());
    if(ret < 0){
        ERR_PRT("error connect %d\n",ret);
        return -1;
    }

    int timeout = 3000;
	
	if(nn_setsockopt(req_fd,NN_SOL_SOCKET,NN_RCVTIMEO,&timeout,sizeof(timeout)) < 0){
        ERR_PRT("error nn_setsockopt\n ");
    }

    return 0;
}

int IPC_REQUIRE::close()
{
    if(req_fd > 0){
        nn_close(req_fd);
        req_fd = -1;
    }
    
    return 0;
}

int IPC_REQUIRE::send_recv_sync(char *data, int length, std::string& repStr)
{
    int ret = 0;
    if(req_fd > 0 && data){
        ret = nn_send(req_fd,data,length,0);
        if(ret < 0){
            ERR_PRT("error send data %d\n",ret);
            return -1;
        }

        char *recvStr = nullptr;
        ret = nn_recv(req_fd,&recvStr,NN_MSG,0);
        if(ret < 0){
            ERR_PRT("error recv data\n");
            return -1;
        }

        repStr.assign(recvStr,ret);
    }

    return 0;
}

// std::string IPC_REQUIRE::require_and_async(char *data, int length, int timeoutMs)
// {
//     // 待实现，计划使用std：：future + std::async实现
//     return std::string();
// }