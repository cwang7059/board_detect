#ifndef _TIMERTOOL_H_
#define _TIMERTOOL_H_

#include <functional>
#include <signal.h>
#include <time.h>
#include <sys/types.h>


typedef   std::function<void (void*)>   timeEvent;

class timerTool
{
private:
    private:
    timer_t             lTimer;
    struct sigevent     lcEvent;
    struct itimerspec   its;

    const timeEvent    tEve;
    void*         attr;

protected:
    static void timer_callback(union sigval sv);

public:
/*
 * ms:首次启动延时ms
 * interval:间隔时间ms，0为不循环
 * event:回调函数
*/
    timerTool( timeEvent event,void* eventAttr);  
    ~timerTool();

/*interval为0时可以多次启动，interval 不为0时无需多次启动*/
    int start(int ms, int interval); 

    int stop();
};


#endif