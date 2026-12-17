#ifndef _IPC_NN_PUB_H_
#define _IPC_NN_PUB_H_
#include <string>

/*
*   消息发布，将消息在指定的url上广播出去
*/
class IPC_PUBLIC{
public:
    static IPC_PUBLIC* createInstance(const char* url);
    int create();
    int close();

    int publicMsg(const char* msg,int length);

protected:
    IPC_PUBLIC(std::string pubUrl);
    IPC_PUBLIC(const IPC_PUBLIC&) = delete;
    IPC_PUBLIC& operator=(const IPC_PUBLIC&) = delete;

    ~IPC_PUBLIC();
private:
    int pub_fd;
    std::string url;
};


#endif