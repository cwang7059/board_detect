#include "vgsDraw.h"
#include "mlog4cplus.h"


VIDEO_FRAME_INFO_S *vsg_task_draw_rect(VIDEO_FRAME_INFO_S *inFrame, AlgorObjectArray &detectInfo)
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
    VGS_DRAW_LINE_S crossbowTarget[4] = {};
    // 竖线
    crossbowTarget[0].stStartPoint.s32X = inFrame->stVFrame.u32Width/2;
    crossbowTarget[0].stStartPoint.s32Y = inFrame->stVFrame.u32Height/2 - 60;

    crossbowTarget[0].stEndPoint.s32X = inFrame->stVFrame.u32Width/2;
    crossbowTarget[0].stEndPoint.s32Y = inFrame->stVFrame.u32Height/2 - 20;
    crossbowTarget[0].u32Thick = 4;
    crossbowTarget[0].u32Color = 0xFFFFFF;

    crossbowTarget[1].stStartPoint.s32X = inFrame->stVFrame.u32Width/2;
    crossbowTarget[1].stStartPoint.s32Y = inFrame->stVFrame.u32Height/2 + 20;
    crossbowTarget[1].stEndPoint.s32X = inFrame->stVFrame.u32Width/2;
    crossbowTarget[1].stEndPoint.s32Y = inFrame->stVFrame.u32Height/2 + 60;
    crossbowTarget[1].u32Thick = 4;
    crossbowTarget[1].u32Color = 0xFFFFFF;

    // 横线
    crossbowTarget[2].stStartPoint.s32X = inFrame->stVFrame.u32Width/2 - 60;
    crossbowTarget[2].stStartPoint.s32Y = inFrame->stVFrame.u32Height/2 ;
    crossbowTarget[2].stEndPoint.s32X = inFrame->stVFrame.u32Width/2 - 20;
    crossbowTarget[2].stEndPoint.s32Y = inFrame->stVFrame.u32Height/2 ;
    crossbowTarget[2].u32Thick = 4;
    crossbowTarget[2].u32Color = 0xFFFFFF;

    crossbowTarget[3].stStartPoint.s32X = inFrame->stVFrame.u32Width/2 + 20;
    crossbowTarget[3].stStartPoint.s32Y = inFrame->stVFrame.u32Height/2 ;
    crossbowTarget[3].stEndPoint.s32X = inFrame->stVFrame.u32Width/2 + 60;
    crossbowTarget[3].stEndPoint.s32Y = inFrame->stVFrame.u32Height/2 ;
    crossbowTarget[3].u32Thick = 4;
    crossbowTarget[3].u32Color = 0xFFFFFF;

    s32Ret = HI_MPI_VGS_AddDrawLineTaskArray(hHandle,&vgs_task_attr,crossbowTarget,4);
    if (HI_SUCCESS != s32Ret)
    {
        HI_MPI_VGS_CancelJob(hHandle);
        ERR_PRT("HI_MPI_VGS_AddDrawLineTaskArray failed, s32Ret:0x%x\n", s32Ret);
    }


    // 临时增加裁剪区域框显示
    // VGS_ADD_COVER_S cover_cut = {};
    // cover_cut.enCoverType = COVER_QUAD_RANGLE;
    // cover_cut.stQuadRangle.stPoint[0].s32X = 200;
    // cover_cut.stQuadRangle.stPoint[0].s32Y = 200;

    // cover_cut.stQuadRangle.stPoint[1].s32X = inFrame->stVFrame.u32Width - 200;
    // cover_cut.stQuadRangle.stPoint[1].s32Y = 200;

    // cover_cut.stQuadRangle.stPoint[2].s32X = 200;
    // cover_cut.stQuadRangle.stPoint[2].s32Y = inFrame->stVFrame.u32Height - 200;

    // cover_cut.stQuadRangle.stPoint[3].s32X = inFrame->stVFrame.u32Width - 200;
    // cover_cut.stQuadRangle.stPoint[3].s32Y = inFrame->stVFrame.u32Height - 200;

    // cover_cut.stQuadRangle.bSolid = 0; // 空心
    // cover_cut.stQuadRangle.u32Thick = 4;




    // s32Ret = HI_MPI_VGS_AddCoverTask(hHandle,&vgs_task_attr, &cover_cut);
    // if (HI_SUCCESS != s32Ret)
    // {
    //     HI_MPI_VGS_CancelJob(hHandle);
    //     ERR_PRT("HI_MPI_VGS_AddDrawLineTaskArray failed, s32Ret:0x%x\n", s32Ret);
    // }
    
    std::vector<VGS_DRAW_LINE_S> vectorCover;

    //INFO_PRT("detectInfo.pts %ld,frame.pts %ld\n",detectInfo.pts,inFrame->stVFrame.u64PTS);

    for(int i(0);i<detectInfo.nums;i++){
        // 参数错误检查
        if(detectInfo.rect[i].x <= 0 || detectInfo.rect[i].y <= 0 || 
            detectInfo.rect[i].w <= 0 || detectInfo.rect[i].h <= 0){
            ERR_PRT("target rect error x %d,y %d,w %d h %d\n",
                detectInfo.rect[i].x,detectInfo.rect[i].y,detectInfo.rect[i].w,detectInfo.rect[i].h);
                
            continue;
        }

        constexpr int lines = 8;
        VGS_DRAW_LINE_S vgs_lines[lines] = {};

        // vgs_cover.enCoverType = COVER_QUAD_RANGLE;
        // vgs_cover.stQuadRangle.bSolid = HI_FALSE;
        // vgs_cover.stQuadRangle.u32Thick = 4;
        // vgs_cover.u32Color = 0xFFFFFF;

        int x = detectInfo.rect[i].x ;//+ (detectInfo.rect[i].x&1);
        int y = detectInfo.rect[i].y ;//+ (detectInfo.rect[i].y&1);
        int w = detectInfo.rect[i].w + (detectInfo.rect[i].w&1);
        int h = detectInfo.rect[i].h + (detectInfo.rect[i].h&1);

        // 计算图像中心点坐标
        x += w/2;
        y += h/2;

        x += x&1;
        y += y&1;

        int bc = (w>h)?h:w;

        int lt_x = x - 2*bc;
        int lt_y = y - 2*bc;

        int rt_x = x + 2*bc;
        int rt_y = y - 2*bc;

        int ld_x = x - 2*bc;
        int ld_y = y + 2*bc;


        int rd_x = x + 2*bc;
        int rd_y = y + 2*bc;

        
        vgs_lines[0].stStartPoint.s32X = lt_x;
        vgs_lines[0].stStartPoint.s32Y = lt_y;
        vgs_lines[0].stEndPoint.s32X = lt_x + bc;
        vgs_lines[0].stEndPoint.s32Y = lt_y ;
        vgs_lines[0].u32Thick = 4;
        vgs_lines[0].u32Color = 0xFFFFFF;


        vgs_lines[1].stStartPoint.s32X = lt_x;
        vgs_lines[1].stStartPoint.s32Y = lt_y;
        vgs_lines[1].stEndPoint.s32X = lt_x;
        vgs_lines[1].stEndPoint.s32Y = lt_y + bc;
        vgs_lines[1].u32Thick = 4;
        vgs_lines[1].u32Color = 0xFFFFFF;


        vgs_lines[2].stStartPoint.s32X = rt_x;
        vgs_lines[2].stStartPoint.s32Y = rt_y;
        vgs_lines[2].stEndPoint.s32X = rt_x - bc;
        vgs_lines[2].stEndPoint.s32Y = rt_y;
        vgs_lines[2].u32Thick = 4;
        vgs_lines[2].u32Color = 0;


        vgs_lines[3].stStartPoint.s32X = rt_x;
        vgs_lines[3].stStartPoint.s32Y = rt_y;
        vgs_lines[3].stEndPoint.s32X = rt_x;
        vgs_lines[3].stEndPoint.s32Y = rt_y + bc;
        vgs_lines[3].u32Thick = 4;
        vgs_lines[3].u32Color = 0;


        vgs_lines[4].stStartPoint.s32X = rd_x;
        vgs_lines[4].stStartPoint.s32Y = rd_y;
        vgs_lines[4].stEndPoint.s32X = rd_x - bc;
        vgs_lines[4].stEndPoint.s32Y = rd_y;
        vgs_lines[4].u32Thick = 4;
        vgs_lines[4].u32Color = 0xFFFFFF;


        vgs_lines[5].stStartPoint.s32X = rd_x;
        vgs_lines[5].stStartPoint.s32Y = rd_y + 4;
        vgs_lines[5].stEndPoint.s32X = rd_x;
        vgs_lines[5].stEndPoint.s32Y = rd_y - bc;
        vgs_lines[5].u32Thick = 4;
        vgs_lines[5].u32Color = 0xFFFFFF;




        vgs_lines[6].stStartPoint.s32X = ld_x;
        vgs_lines[6].stStartPoint.s32Y = ld_y;
        vgs_lines[6].stEndPoint.s32X = ld_x + bc;
        vgs_lines[6].stEndPoint.s32Y = ld_y;
        vgs_lines[6].u32Thick = 4;
        vgs_lines[6].u32Color = 0;

        vgs_lines[7].stStartPoint.s32X = ld_x;
        vgs_lines[7].stStartPoint.s32Y = ld_y;
        vgs_lines[7].stEndPoint.s32X = ld_x;
        vgs_lines[7].stEndPoint.s32Y = ld_y - bc;
        vgs_lines[7].u32Thick = 4;
        vgs_lines[7].u32Color = 0;

        // for(int i(0);i<8;i++){
        //     INFO_PRT("vgs_lines[%d] start(%d,%d) end(%d,%d)) \n",i,vgs_lines[i].stStartPoint.s32X,vgs_lines[i].stStartPoint.s32Y,
        //                                                         vgs_lines[i].stEndPoint.s32X,vgs_lines[i].stEndPoint.s32Y)
        // }

        // 目标十字线
        // vgs_lines[8].stStartPoint.s32X = x;
        // vgs_lines[8].stStartPoint.s32Y = y - bc;
        // vgs_lines[8].stEndPoint.s32X = x;
        // vgs_lines[8].stEndPoint.s32Y = y - 2*bc;
        // vgs_lines[8].u32Thick = 4;
        // vgs_lines[8].u32Color = 0xFFFFFF;

        // vgs_lines[9].stStartPoint.s32X = x + bc;
        // vgs_lines[9].stStartPoint.s32Y = y;
        // vgs_lines[9].stEndPoint.s32X = x + 2*bc;
        // vgs_lines[9].stEndPoint.s32Y = y;
        // vgs_lines[9].u32Thick = 4;
        // vgs_lines[9].u32Color = 0xFFFFFF;


        // vgs_lines[10].stStartPoint.s32X = x;
        // vgs_lines[10].stStartPoint.s32Y = y + bc;
        // vgs_lines[10].stEndPoint.s32X = x;
        // vgs_lines[10].stEndPoint.s32Y = y + 2*bc;
        // vgs_lines[10].u32Thick = 4;
        // vgs_lines[10].u32Color = 0xFFFFFF;


        // vgs_lines[11].stStartPoint.s32X = x - bc;
        // vgs_lines[11].stStartPoint.s32Y = y;
        // vgs_lines[11].stEndPoint.s32X = x - 2*bc;
        // vgs_lines[11].stEndPoint.s32Y = y;
        // vgs_lines[11].u32Thick = 4;
        // vgs_lines[11].u32Color = 0xFFFFFF;
       

        s32Ret = HI_MPI_VGS_AddDrawLineTaskArray(hHandle, &vgs_task_attr, vgs_lines, lines);
        if (HI_SUCCESS != s32Ret)
        {
            HI_MPI_VGS_CancelJob(hHandle);
            ERR_PRT("HI_MPI_VGS_AddDrawLineTaskArray failed, s32Ret:0x%x\n", s32Ret);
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
