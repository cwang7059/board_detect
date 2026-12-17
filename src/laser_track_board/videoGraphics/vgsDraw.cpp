#include "vgsDraw.h"
#include "mlog4cplus.h"
#include "sysRunCfg.h"
extern DevSysRunCfg sysRunCfg;

VIDEO_FRAME_INFO_S *vsg_task_draw_rect(VIDEO_FRAME_INFO_S *inFrame, AlgorResult &detectInfo)
{
    VGS_HANDLE hHandle;
    HI_S32 s32Ret = HI_MPI_VGS_BeginJob(&hHandle);
    if (s32Ret != 0)
    {
        ERR_PRT("error HI_MPI_VGS_BeginJob %x\n", s32Ret);
        return nullptr;
    }

    VGS_TASK_ATTR_S vgs_task_attr = {};
    vgs_task_attr.stImgIn = *inFrame;
    vgs_task_attr.stImgOut = *inFrame;

    // 十字标
    VGS_DRAW_LINE_S crossbowTarget[2] = {};
    // 竖线
    crossbowTarget[0].stStartPoint.s32X = sysRunCfg.xTrackEccentric;//->stVFrame.u32Width / 2;
    crossbowTarget[0].stStartPoint.s32Y = sysRunCfg.yTrackEccentric - 60;//->stVFrame.u32Height / 2 - 60;

    crossbowTarget[0].stEndPoint.s32X = sysRunCfg.xTrackEccentric;;//inFrame->stVFrame.u32Width / 2;
    crossbowTarget[0].stEndPoint.s32Y = sysRunCfg.yTrackEccentric + 60;;//inFrame->stVFrame.u32Height / 2 + 60;
    crossbowTarget[0].u32Thick = 4;
    crossbowTarget[0].u32Color = 0xFF0000;

    // 横线
    crossbowTarget[1].stStartPoint.s32X = sysRunCfg.xTrackEccentric - 60; // inFrame->stVFrame.u32Width / 2 - 60;
    crossbowTarget[1].stStartPoint.s32Y = sysRunCfg.yTrackEccentric;//inFrame->stVFrame.u32Height / 2;

    crossbowTarget[1].stEndPoint.s32X = sysRunCfg.xTrackEccentric + 60;; //inFrame->stVFrame.u32Width / 2 + 60;
    crossbowTarget[1].stEndPoint.s32Y = sysRunCfg.yTrackEccentric;//inFrame->stVFrame.u32Height / 2;
    crossbowTarget[1].u32Thick = 4;
    crossbowTarget[1].u32Color = 0xFF0000;

    s32Ret = HI_MPI_VGS_AddDrawLineTaskArray(hHandle, &vgs_task_attr, crossbowTarget, 2);
    if (HI_SUCCESS != s32Ret)
    {
        HI_MPI_VGS_CancelJob(hHandle);
        ERR_PRT("HI_MPI_VGS_AddDrawLineTaskArray failed, s32Ret:0x%x\n", s32Ret);
    }

    std::vector<VGS_ADD_COVER_S> vectorCover;

    for (int i(0); i < detectInfo.nums; i++)
    {
        // 参数错误检查
         if(detectInfo.rect[i].x <= 0 || detectInfo.rect[i].y <= 0 || 
            detectInfo.rect[i].w <= 0 || detectInfo.rect[i].h <= 0){
            ERR_PRT("target rect error x %d,y %d,w %d h %d\n",
                detectInfo.rect[i].x,detectInfo.rect[i].y,detectInfo.rect[i].w,detectInfo.rect[i].h);
                
            continue;
        }

        VGS_ADD_COVER_S vgs_cover = {};

        vgs_cover.enCoverType = COVER_QUAD_RANGLE;
        vgs_cover.stQuadRangle.bSolid = HI_FALSE;
        vgs_cover.stQuadRangle.u32Thick = 4;
        vgs_cover.u32Color = 0xFF0000;

        int x = detectInfo.rect[i].x + (detectInfo.rect[i].x & 1);
        int y = detectInfo.rect[i].y + (detectInfo.rect[i].y & 1);
        int w = detectInfo.rect[i].w + (detectInfo.rect[i].w & 1);
        int h = detectInfo.rect[i].h + (detectInfo.rect[i].h & 1);

        vgs_cover.stQuadRangle.stPoint[0] = {x, y};
        vgs_cover.stQuadRangle.stPoint[1] = {x + w, y};
        vgs_cover.stQuadRangle.stPoint[2] = {x, y + h};
        vgs_cover.stQuadRangle.stPoint[3] = {x + w, y + h};
        // INFO_PRT("x %d,y %d,w %d,h %d\n",x,y,w,h);
        vectorCover.push_back(vgs_cover);
    }

    if (!vectorCover.empty())
    {
        s32Ret = HI_MPI_VGS_AddCoverTaskArray(hHandle, &vgs_task_attr, vectorCover.data(), vectorCover.size());
        if (s32Ret != HI_SUCCESS)
        {
            HI_MPI_VGS_CancelJob(hHandle);
            ERR_PRT("error HI_MPI_VGS_AddCoverTaskArray %x\n", s32Ret);
        }
    }

    s32Ret = HI_MPI_VGS_EndJob(hHandle);
    if (HI_SUCCESS != s32Ret)
    {
        HI_MPI_VGS_CancelJob(hHandle);
        ERR_PRT("HI_MPI_VGS_EndJob failed, s32Ret:0x%x\n", s32Ret);
    }

    return inFrame;
}
