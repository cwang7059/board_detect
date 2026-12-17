#ifndef _SERIAL_SERVER_H_
#define _SERIAL_SERVER_H_

#include "serial_common.h"
#include "asyncBase.h"
#include "readerwriterqueue.h"
#include "nodeCommonDef.h"

#include <memory>

#define MAX_NUM_COM_DEVIDE  2
#define MAX_NUM_NET_DEVIDE  4
#define MAX_NUM_DEVIDE  (MAX_NUM_COM_DEVIDE + MAX_NUM_NET_DEVIDE)

template <typename T>
class BiDirectionalQueueManager;


class netMsgServer:public cmdParser{
public:
    netMsgServer(BiDirectionalQueueManager<std::string>& mq);
    virtual ~netMsgServer();

    virtual int protocalParse(int fd,const char* ,int ,std::string&) override;
    
    int devNodeInit();
    
private:
    int dataRouter();

private:

    std::unique_ptr<serialTool> comTool;
    bool quitFlag;
    std::unique_ptr<ThreadHelper>   thrTransSend; 
    BiDirectionalQueueManager<std::string>& comQue;
};



template <typename T>
class BiDirectionalQueueManager{
public:
    explicit BiDirectionalQueueManager():recvQ(256),sendQ(256){

    }

    bool try_enqueue_sendQ(T const& element){
        return sendQ.try_enqueue(element);
    }

    bool try_dequeue_sendQ(T& element){
        return sendQ.try_dequeue(element);
    }

    template<typename U, typename Rep, typename Period>
    bool wait_dequeue_timed_sendQ(U& element,std::chrono::duration<Rep, Period> const& timeout){
        return sendQ.wait_dequeue_timed(element,timeout);
    }

    bool try_enqueue_recvQ(T const& element){
        return recvQ.try_enqueue(element);
    }

    bool try_dequeue_recvQ(T& element){
        return recvQ.try_dequeue(element);
    }

    template<typename U, typename Rep, typename Period>
    bool wait_dequeue_timed_recvQ(U& element,std::chrono::duration<Rep, Period> const& timeout){
        return recvQ.wait_dequeue_timed(element,timeout);
    }


private:
    moodycamel::BlockingReaderWriterQueue<T> recvQ,sendQ;
};
#endif