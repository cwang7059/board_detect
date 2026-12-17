#ifndef __MIRROR_PID_H__
#define __MIRROR_PID_H__


#define PI 3.1415926
typedef struct
{              // 控制器K(B0*Z+B1)/(Z+A1)
    float fIn; // lnput:
    float fK;  // Parameter: 系数1
    float fB0; // Parameter: 系数2
    float fB1;
    float fA1;
    float fInLast;
    float fOutLast;
    float UP_LIMIT;
    float DOWN_LIMIT;
    float fOut; // Output:U(lk)控制器
    float fTs;
    void (*calc)(); // Pointer to calculation function
} CONTROLLER_LEADLAG;
//typedef CONTROLLER_LEADLAG *CONTROLLER_LEADLAG handle;

void controller_leadag_init(CONTROLLER_LEADLAG *v, float fK, float fFreqUp, float fFreqDown, float fTs, float fLimitUp, float fLimitDown);

void controlle_leadLag_cal(CONTROLLER_LEADLAG *v);


#endif