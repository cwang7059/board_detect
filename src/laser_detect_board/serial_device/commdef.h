#ifndef _COMMDEF_H_
#define _COMMDEF_H_
#include <sys/time.h>

#define TURNTABLE_LEFT_THRESHOLD        90
#define TURNTABLE_RIGHT_THRESHOLD       (-90)
#define TURNTABLE_UP_THRESHOLD          65
#define TURNTABLE_DOWN_THRESHOLD        (-10)

struct turnTableScanCfg
{
    int tiltUp;
    int tiltDown;
    int panLeft;
    int panRight;
    int panSpd;
    float tiltSpd;
};

// 引导目标信息
struct  targetGuideCfg
{
    float               azimuth;
    float               pitch;
    struct timeval      expTime;
};

#endif