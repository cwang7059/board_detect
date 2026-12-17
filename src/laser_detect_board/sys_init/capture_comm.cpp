#include "capture_init.h"
#include "capture_comm.h"
#include "mlog4cplus.h"


/*  从指定的vpss chn中获取一帧图像，接口会自动映射物理地址到虚拟地址。vpss chn 需要提前设置相关属性才可以获取,参考mpp文档.
*	@timeout ms
*/
int vpssChn_frame_get(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,VIDEO_FRAME_INFO_S* frame,int timeout){
	int ret = HI_MPI_VPSS_GetChnFrame(VpssGrp,VpssChn,frame,timeout);
	if(ret < 0){
		ERR_PRT("HI_MPI_VPSS_GetChnFrame vpss grp %d,chn %d, error %x\n",VpssGrp,VpssChn,ret);
		return ret;
	}

	int image_size = 0;
	switch (frame->stVFrame.enPixelFormat)
	{
	case PIXEL_FORMAT_YVU_SEMIPLANAR_420:
		image_size = frame->stVFrame.u32Height * frame->stVFrame.u32Stride[0] * 3 / 2;
		break;
	case PIXEL_FORMAT_YUV_400:
		image_size = frame->stVFrame.u32Height * frame->stVFrame.u32Stride[0];
		break;

	case PIXEL_FORMAT_BGR_888:
		image_size = frame->stVFrame.u32Height * frame->stVFrame.u32Stride[0] * 3;
		break;
	default:
		ERR_PRT("not support %d\n",frame->stVFrame.enPixelFormat);
		break;
	}
	 
	HI_VOID* pdata = HI_MPI_SYS_MmapCache(frame->stVFrame.u64PhyAddr[0],image_size);
	frame->stVFrame.u64VirAddr[0] = (HI_U64)pdata ;
	//frame->stVFrame.u64VirAddr[1] = frame->stVFrame.u64VirAddr[0] + frame->stVFrame.u32Height * frame->stVFrame.u32Stride[0];
	return 0;
}

/*  
*	图像使用完成后需尽快释放
*/
int vpssChn_frame_release(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,VIDEO_FRAME_INFO_S* frame){
	int image_size = 0;
	switch (frame->stVFrame.enPixelFormat)
	{
	case PIXEL_FORMAT_YVU_SEMIPLANAR_420:
		image_size = frame->stVFrame.u32Height * frame->stVFrame.u32Stride[0] * 3 / 2;		
		break;
	case PIXEL_FORMAT_YUV_400:
		image_size = frame->stVFrame.u32Height * frame->stVFrame.u32Stride[0];
		break;
	case PIXEL_FORMAT_BGR_888:
		image_size = frame->stVFrame.u32Height * frame->stVFrame.u32Stride[0] * 3;
		break;

	default:
		ERR_PRT("not support %d\n",frame->stVFrame.enPixelFormat);
		break;
	}

	if(HI_MPI_SYS_Munmap((HI_VOID*)frame->stVFrame.u64VirAddr[0],image_size) != HI_SUCCESS){
		ERR_PRT("error vpss grp %d,chn %d ,HI_MPI_SYS_Munmap\n",VpssGrp,VpssChn);
	}
	frame->stVFrame.u64VirAddr[0] = frame->stVFrame.u64VirAddr[1] = frame->stVFrame.u64VirAddr[2] = 0;

	HI_S32 s32Ret = HI_MPI_VPSS_ReleaseChnFrame(VpssGrp,VpssChn,frame);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("error release frame from vpss %d chn %d with %x\n",VpssGrp,VpssChn,s32Ret);
	}
	
	return s32Ret;
}

int vpssChn_set(VPSS_GRP VpssGrp, VPSS_CHN VpssChn,PIC_SIZE_E pic_size, int depth)
{
    VPSS_CHN_ATTR_S chn_attr = {};
    HI_S32 s32Ret = HI_MPI_VPSS_GetChnAttr(VpssGrp,VpssChn,&chn_attr);
    if(s32Ret != HI_SUCCESS){
        ERR_PRT("error HI_MPI_VPSS_GetChnAttr %x\n",s32Ret);
        return -1;
    }

    SIZE_S stSize;
    if(SAMPLE_COMM_SYS_GetPicSize(pic_size,&stSize) == HI_FAILURE){
        ERR_PRT("error pic_size %x\n");
        return -1;
    }

//	chn_attr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    chn_attr.u32Width = stSize.u32Width;
    chn_attr.u32Height = stSize.u32Height;
    chn_attr.u32Depth = depth;

    s32Ret = HI_MPI_VPSS_SetChnAttr(VpssGrp,VpssChn,&chn_attr);
    if(s32Ret != HI_SUCCESS){
        ERR_PRT("error HI_MPI_VPSS_SetChnAttr %x\n",s32Ret);
        return -1;
    }
    
    return 0;
}
