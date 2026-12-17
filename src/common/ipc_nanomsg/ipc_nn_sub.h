#ifndef _IPC_NN_SUB_H_
#define _IPC_NN_SUB_H_
#include <string>
#include <thread>
class ipc_nn_sub
{
public:
    ipc_nn_sub(std::string subUrl);
    virtual ~ipc_nn_sub();

    int create();
    int close();

    int subMessage(const char* title,int length);

    virtual int message_recv(char* msg,int length) = 0;

protected:
    virtual int run();
protected:
    bool run_flag;
    int sub_fd;
    std::string url;
    std::thread *thr_submsg;
};

#endif