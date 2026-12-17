#ifndef ASYNCBASE_H
#define ASYNCBASE_H

#include <memory>
#include <functional>
#include <thread>
#include <future>
#include <condition_variable>
#include <iostream>
#include <pthread.h>
#include <vector>

#include <sys/time.h>
#include "mlog4cplus.h"


class ThreadHelper {
public:

    // THRFUN如果需要退出返回非0值
    using THRFUN = std::function<int()>;

    ThreadHelper(THRFUN sfun, bool once = false,std::vector<int> cpu_core = {}) : quitFlag(once), thread_function(std::move(sfun)),cpu_ids(cpu_core)
    {
        // 这里要注意下，对于线程来说sfun是个临时变量，所以需要保存到thread_function。
        thr_handle = std::thread([&](){
           if(cpu_ids.empty() == false) set_thread_affinity(cpu_ids);

            do{  
                if(thread_function() != 0)
                {
                    quitFlag = true;
                    break;
                }
            }while(!quitFlag); });
    }

    ~ThreadHelper(){
        thrstop();
    }

    bool isRunning(){return !quitFlag;}

    void thrstop() {
        quitFlag = true;
        if(thr_handle.joinable() == true){
            thr_handle.join();
             std::cout <<"thread stop \n";
        }
    }

    void set_thread_affinity(std::vector<int>& cpu_ids) {
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        for(auto core_id : cpu_ids){
            CPU_SET(core_id, &cpuset);
        }
        
        pthread_t current_thread = pthread_self();
        if (pthread_setaffinity_np(current_thread, sizeof(cpu_set_t), &cpuset)) {
            ERR_PRT("Error calling pthread_setaffinity_np\n");
        }
    }
private:
    std::atomic_bool quitFlag;
    std::thread thr_handle;
    std::vector<int>  cpu_ids;
    std::function<int()> thread_function;
};

template <typename OBJ>
class notifyCond
{
private:
    OBJ                 param;
    std::atomic_bool    flagNotify;
    std::mutex          mutex_notify;
    std::condition_variable cond_var;

public:
    notifyCond():flagNotify(false){}
    ~notifyCond(){}

    void conditionPub(OBJ& obj){
        std::unique_lock<std::mutex> ulock(mutex_notify);
        flagNotify.store(true);
        cond_var.notify_one();
        param = obj;

    }

    int conditionWait(std::chrono::milliseconds time,OBJ& _left){
        std::unique_lock<std::mutex> ulock(mutex_notify); 
        if(cond_var.wait_for(ulock,time,[&](){return flagNotify.load();})){
            _left = std::move(param);
            flagNotify.store(false);
            return 0;
        }

        return -1;
    }
};

template <>
class notifyCond<void>
{
private:

    std::atomic_bool    flagNotify;
    std::mutex          mutex_notify;
    std::condition_variable cond_var;

public:
    notifyCond():flagNotify(false){}
    ~notifyCond(){}

    void conditionPub(){
        std::unique_lock<std::mutex> ulock(mutex_notify);
        flagNotify.store(true);
        cond_var.notify_one();

    }


    int conditionWait(std::chrono::milliseconds time){
        std::unique_lock<std::mutex> ulock(mutex_notify);
        if(cond_var.wait_for(ulock,time,[&](){return flagNotify.load();})){
            flagNotify.store(false);
            return 0;
        }

        return -1;
    }
};


class TIMEUSEHelper{
public:
    TIMEUSEHelper(){gettimeofday(&st,nullptr);}
    ~TIMEUSEHelper(){
        gettimeofday(&et,nullptr);
        // 这里有个问题，打印出来的行号不是调用处。得想办法将打印展开到调用处！
        INFO_PRT("TIMEUSE %ld us\n",(et.tv_sec -st.tv_sec)*1000*1000 + (et.tv_usec - st.tv_usec));
    }
private:
    
    struct timeval st,et;
};
#endif
