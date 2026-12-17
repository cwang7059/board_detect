#ifndef _IPC_NN_RESPONSE_H_
#define _IPC_NN_RESPONSE_H_

#include <string>
#include <thread>
/*
* 基于nanomsg框架的rep，req模式，封装其接口。
*/

//可以理解为server，接收请求并响应。类似与tcp短连接。
class IPC_RESPONSE{
public:
    IPC_RESPONSE(const char* repUrl);
    virtual ~IPC_RESPONSE();
   

    int create();
    int close();
    /*
        由使用者实现。此函数为接收到请求的回调。
        strReq，length 请求字符串及长度
        str_rep 存储响应字符串。
        返回值为str_rep字符串的长度。
    */
    virtual int recv_require(char* strReq,int length,std::string& str_rep) = 0;
protected:
    void run();

protected:
    bool thr_run_flag;
    int rep_fd;
    std::string url;
    std::thread *thr_listen;
    std::string str_response; 
};





/*
class IPC_REQUIRE{
public:
    IPC_REQUIRE(const char* reqUrl);


protected:
    int rep_fd;
};



class IPC_SELECT{
public:
    IPC_SELECT();

};
*/

#endif