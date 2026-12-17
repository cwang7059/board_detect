#ifndef _IPC_NN_REQUEIRE_H_
#define _IPC_NN_REQUEIRE_H_
#include <string>

class IPC_REQUIRE{
public:
    IPC_REQUIRE();
    ~IPC_REQUIRE();
    int connect(std::string repUrl);
    int close();

    /*
    *   发送请求后等待数据返回。
    *   msg的空间由用户创建，返回值为msg的长度
    */
    int send_recv_sync(char* data,int length,std::string& repStr);

   // std::string require_and_async(char* data,int length,int timeoutMs);

protected:
    int req_fd;
    std::string url;
};

#endif