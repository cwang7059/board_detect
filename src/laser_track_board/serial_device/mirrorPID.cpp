#include "mirrorPID.h"


void controller_leadag_init(CONTROLLER_LEADLAG *v, float fK, float fFreqUp, float fFreqDown, float fTs, float fLimitUp, float fLimitDown)
{
    v->fB1= (2*PI*fFreqUp*fTs-2)/(2+2*PI*fFreqDown*fTs);
    v->fB0 = (2 * PI*fFreqUp * fTs + 2) / (2 + 2 * PI *fFreqDown * fTs);
    v->fA1 = (2 - 2 * PI*fFreqDown * fTs) / (2 + 2 * PI *fFreqDown * fTs);
    v->fK = fK;
    v->fOutLast = 0;
    v->fInLast = 0;
    v->fOut = 0;
    v->fIn = 0;
    v->DOWN_LIMIT = fLimitDown;
    v->UP_LIMIT = fLimitUp;
    v->fTs = fTs;
}


void controlle_leadLag_cal(CONTROLLER_LEADLAG *v)
{
    v->fOut = (v->fK) * (v->fInLast * v->fB1 + v->fIn * v->fB0) + v->fA1 * v->fOutLast;
    if (v->fOut > v->UP_LIMIT)
        v->fOut = v->UP_LIMIT;

    if (v->fOut < v->DOWN_LIMIT)
        v->fOut = v->DOWN_LIMIT;

    v->fOutLast = v->fOut;
    v->fInLast = v->fIn;
}