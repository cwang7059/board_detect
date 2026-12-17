#include "timeTool.h"

#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <memory.h>

timerTool::timerTool(timeEvent event,void* eventAttr):
    tEve(event),attr(eventAttr)
{      
    memset(&lcEvent,0,sizeof(struct sigevent));
    lcEvent.sigev_notify = SIGEV_THREAD;
    lcEvent.sigev_value.sival_ptr = this;
    lcEvent.sigev_notify_function = timerTool::timer_callback;

    if(timer_create(CLOCK_MONOTONIC,&lcEvent,&lTimer) < 0){
        printf("timer_create failed\n");
    }
}

timerTool::~timerTool()
{
    timer_delete(lTimer);
}

int timerTool::start(int ms, int interval)
{
    if(ms <= 0 && interval <= 0)
        return -1;

    its.it_value.tv_sec = ms/1000;
    its.it_value.tv_nsec = (ms%1000)*1000;
    its.it_interval.tv_sec = interval/1000;
    its.it_interval.tv_nsec = (interval%1000)*1000;

    if (timer_settime(lTimer, 0, &its, NULL) < 0)
    {
        printf("error timer_settime \n");
        return -1;
    }
   
    return 0;
}

int timerTool::stop()
{
    struct itimerspec   zeroTime = {};
    if(timer_settime(lTimer, 0, &zeroTime, NULL) < 0){
        printf("error timerTool stop\n");
        return -1;
    }

    return 0;
}

void timerTool::timer_callback(union sigval sv)
{
    timerTool* this_prt = static_cast<timerTool*>(sv.sival_ptr);
    this_prt->tEve(this_prt->attr);
}
