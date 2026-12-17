#include "sample_comm.h"
#include "mlog4cplus.h"
#include "capture_init.h"
#include "capture_comm.h"
#include "vgsDraw.h"
//#include "imgAlgorManager.h"

#include "opencv/cv.h"
#include "opencv2/core.hpp"

#include <sys/select.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/time.h>



#include <condition_variable>
#include <thread>
#include <mutex>



#include <sys/time.h>


#include "asyncBase.h"
#include "sysRunCfg.h"

extern DevSysRunCfg      sysRunCfg;


static SAMPLE_VENC_GETSTREAM_PARA_S *thr_stPara = NULL;
SAMPLE_VI_CONFIG_S g_stViConfig = {};
HI_BOOL g_abChnEnable[4] = {};

HI_S32 Set_H264VUI(VENC_CHN chn){
	VENC_H264_VUI_S h264VUI;
	HI_S32 s32Ret = HI_MPI_VENC_GetH264Vui(chn,&h264VUI);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("get h264 vui error %x\n",s32Ret);
		return HI_FAILURE;
	}

	h264VUI.stVuiTimeInfo.timing_info_present_flag = 1;
	h264VUI.stVuiTimeInfo.fixed_frame_rate_flag = 0;
	h264VUI.stVuiTimeInfo.time_scale = VIS_FRAMERETE * 2;
	h264VUI.stVuiTimeInfo.num_units_in_tick = 1;

	s32Ret = HI_MPI_VENC_SetH264Vui(chn,&h264VUI);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("set h264 vui error %x\n",s32Ret);
		return HI_FAILURE;
	}

	return HI_SUCCESS;
}

int mipi_set_pipe_dump(int pipe){
	VI_DUMP_ATTR_S pipe_dump = {};
	HI_S32 ret = HI_MPI_VI_GetPipeDumpAttr(pipe,&pipe_dump);
	if(ret != HI_SUCCESS){
		ERR_PRT("error HI_MPI_VI_GetPipeDumpAttr pipe %d with %x\n",pipe,ret);
		return -1;
	}

	pipe_dump.bEnable = HI_TRUE;
	pipe_dump.u32Depth = 1;

	ret = HI_MPI_VI_SetPipeDumpAttr(pipe,&pipe_dump);
	if(ret != HI_SUCCESS){
		ERR_PRT("error HI_MPI_VI_SetPipeDumpAttr pipe %d with %x\n",pipe,ret);
		return -1;
	}
	return 0;
}



int mipi_pipe_get_frame(int pipe,VIDEO_FRAME_INFO_S *pstVideoFrame){

}

int mipi_venc_init_jpeg(int vencChn,PIC_SIZE_E enSize)
{	
	HI_U32 				u32Profile_jpeg = 0;
	VENC_CHN_STATUS_S 	stStat 			= {};
	VENC_GOP_ATTR_S 	stGopAttr 		= {};
	
	VENC_GOP_MODE_E 	enGopMode 		= VENC_GOPMODE_NORMALP;
	
	SAMPLE_RC_E 		enRcMode 		= SAMPLE_RC_CBR;
	HI_S32 s32Ret = HI_MPI_VENC_QueryStatus(vencChn, &stStat);
	if (HI_SUCCESS == s32Ret)
	{
		INFO_PRT("-------------clear vi vpss venc--------------------\n");
		
		SAMPLE_COMM_VENC_Stop(vencChn);
	
	}

	s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode, &stGopAttr);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
		
	}
	
	s32Ret = SAMPLE_COMM_VENC_Creat(vencChn, PT_JPEG, enSize, enRcMode, u32Profile_jpeg, &stGopAttr);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("Venc Start failed for %#x!\n", s32Ret);
		return s32Ret;
	}
	INFO_PRT("VencChn[0] SAMPLE_COMM_VENC_Start succss for %#x!\n", s32Ret);

	// 修改jpeg图像编码质量
	VENC_JPEG_PARAM_S jpeg_param = {};
	s32Ret = HI_MPI_VENC_GetJpegParam(vencChn,&jpeg_param);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("ERROR HI_MPI_VENC_GetJpegParam %x\n",s32Ret);
	}

	jpeg_param.u32Qfactor = JPEG_QFACTOR;	
	s32Ret = HI_MPI_VENC_SetJpegParam(vencChn,&jpeg_param);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("ERROR HI_MPI_VENC_SetJpegParam %x\n",s32Ret);
	}

	return HI_SUCCESS;
}

int mipi_venc_init_h264(int vencChn,PIC_SIZE_E enSize){
	HI_U32 				u32Profile_h264 = 0;
	VENC_CHN_STATUS_S 	stStat 			= {};
	VENC_GOP_ATTR_S 	stGopAttr 		= {};
	
	VENC_GOP_MODE_E 	enGopMode 		= VENC_GOPMODE_NORMALP;
	
	SAMPLE_RC_E 		enRcMode 		= SAMPLE_RC_CBR;
	HI_S32 s32Ret = HI_MPI_VENC_QueryStatus(vencChn, &stStat);
	if (HI_SUCCESS == s32Ret)
	{
		INFO_PRT("-------------clear vi vpss venc--------------------\n");
		
		SAMPLE_COMM_VENC_Stop(vencChn);
	
	}

	s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode, &stGopAttr);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
		
	}
	
	s32Ret = SAMPLE_COMM_VENC_Creat(vencChn, PT_H264, enSize, enRcMode, u32Profile_h264, &stGopAttr);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("Venc Start failed for %#x!\n", s32Ret);
		return s32Ret;
	}

	Set_H264VUI(vencChn);

	INFO_PRT("VencChn[0] SAMPLE_COMM_VENC_Start succss for %#x!\n", s32Ret);

	return HI_SUCCESS;
}

int mipi_vpss_init(VPSS_GRP_ATTR_S* stVpssGrpAttr,int grpID)
{
	HI_S32 s32Ret = HI_SUCCESS;

	// stVpssGrpAttr->u32MaxW = stSize.u32Width;
	// stVpssGrpAttr->u32MaxH = stSize.u32Height;
	// stVpssGrpAttr->enPixelFormat = enPixFormat;
	// stVpssGrpAttr->enDynamicRange = enDynamicRange;
	// stVpssGrpAttr->stFrameRate.s32SrcFrameRate = -1;
	// stVpssGrpAttr->stFrameRate.s32DstFrameRate = -1;

	// for GRP0
	VPSS_CHN_ATTR_S stVpssChnAttr[4] = {};
	int vpss_chn_cnt = 4;
	for (int idx = 0; idx < vpss_chn_cnt; idx++)
	{
		g_abChnEnable[idx] = HI_TRUE;
		stVpssChnAttr[idx].u32Width = stVpssGrpAttr->u32MaxW;
		stVpssChnAttr[idx].u32Height = stVpssGrpAttr->u32MaxH;
		stVpssChnAttr[idx].enChnMode = VPSS_CHN_MODE_USER;
		stVpssChnAttr[idx].enCompressMode = COMPRESS_MODE_NONE;
		stVpssChnAttr[idx].enDynamicRange = stVpssGrpAttr->enDynamicRange;
		stVpssChnAttr[idx].enPixelFormat = stVpssGrpAttr->enPixelFormat;
		stVpssChnAttr[idx].stFrameRate.s32SrcFrameRate = -1;
		stVpssChnAttr[idx].stFrameRate.s32DstFrameRate = -1;
		stVpssChnAttr[idx].u32Depth = 0;
		stVpssChnAttr[idx].bMirror = HI_FALSE;
		stVpssChnAttr[idx].bFlip = HI_FALSE;
		stVpssChnAttr[idx].stAspectRatio.enMode = ASPECT_RATIO_NONE;
		stVpssChnAttr[idx].enVideoFormat = VIDEO_FORMAT_LINEAR;
	}

	
	s32Ret = SAMPLE_COMM_VPSS_Start(grpID, g_abChnEnable, stVpssGrpAttr, stVpssChnAttr);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("SAMPLE_COMM_VPSS_Start failed with %d!\n", s32Ret);
		SAMPLE_COMM_VPSS_Stop(grpID, g_abChnEnable);
		return s32Ret;
	}
	INFO_PRT("-----------SAMPLE_COMM_VPSS_Start success! with %d!---------------\n", s32Ret);
	
	return s32Ret;
}

int mipi_vi_init(SAMPLE_VI_CONFIG_S *stViConfig)
{
	int i = 0;
	int ViChn[2] = {0,1};

	combo_dev_t MipiDev[2] = {4,0};
	VI_DEV ViDev[2] = {4,0};
	VI_PIPE ViPipe[2] = {0, 1};

	VI_VPSS_MODE_S stVIVPSSMode={};

	VI_VPSS_MODE_E 	enMastPipeMode 		= VI_OFFLINE_VPSS_OFFLINE;
	WDR_MODE_E 		enWDRMode 			= WDR_MODE_NONE;
	PIXEL_FORMAT_E 	enPixFormat 		= PIXEL_FORMAT_YUV_400;//PIXEL_FORMAT_YVU_SEMIPLANAR_420;
	COMPRESS_MODE_E enCompressMode 		= COMPRESS_MODE_NONE;

	for (i = 0; i < VI_MAX_PIPE_NUM; i++)
	{
		stVIVPSSMode.aenMode[i] = VI_OFFLINE_VPSS_OFFLINE;
	}
	HI_S32 s32Ret = HI_MPI_SYS_SetVIVPSSMode(&stVIVPSSMode);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("HI_MPI_SYS_SetVIVPSSMode failed with %d!\n", s32Ret);
		return HI_FAILURE;
	}
	INFO_PRT("-----------HI_MPI_SYS_SetVIVPSSMode success! with %d!---------------\n", s32Ret);


	SAMPLE_COMM_VI_GetSensorInfo(stViConfig);
	stViConfig->astViInfo[0].stSnsInfo.enSnsType = GY_LVDS_1920_512;//SENSOR0_TYPE;
	stViConfig->s32WorkingViNum = 1;
	
	stViConfig->as32WorkingViId[0] = 0;
	//stViConfig->astViInfo[0].stSnsInfo.enSnsType = SENSOR_TYPE[0];
	stViConfig->astViInfo[0].stSnsInfo.MipiDev = MipiDev[0]; // SAMPLE_COMM_VI_GetComboDevBySensor(stViConfig.astViInfo[0].stSnsInfo.enSnsType, 0);
	stViConfig->astViInfo[0].stSnsInfo.s32BusId = 0;

	stViConfig->astViInfo[0].stDevInfo.ViDev = ViDev[0];
	stViConfig->astViInfo[0].stDevInfo.enWDRMode = enWDRMode;

	stViConfig->astViInfo[0].stPipeInfo.enMastPipeMode = enMastPipeMode;
	stViConfig->astViInfo[0].stPipeInfo.aPipe[0] = ViPipe[0];
	stViConfig->astViInfo[0].stPipeInfo.aPipe[1] = -1;
	stViConfig->astViInfo[0].stPipeInfo.aPipe[2] = -1;
	stViConfig->astViInfo[0].stPipeInfo.aPipe[3] = -1;

	stViConfig->astViInfo[0].stChnInfo.ViChn = ViChn[0];
	stViConfig->astViInfo[0].stChnInfo.enPixFormat = PIXEL_FORMAT_YUV_400;//PIXEL_FORMAT_YVU_SEMIPLANAR_420;//
	stViConfig->astViInfo[0].stChnInfo.enDynamicRange = DYNAMIC_RANGE_SDR8;
	stViConfig->astViInfo[0].stChnInfo.enVideoFormat = VIDEO_FORMAT_LINEAR;
	stViConfig->astViInfo[0].stChnInfo.enCompressMode = enCompressMode;

	stViConfig->as32WorkingViId[1] = 1;
	//stViConfig->astViInfo[1].stSnsInfo.enSnsType = SENSOR_TYPE[1];
	stViConfig->astViInfo[1].stSnsInfo.MipiDev = MipiDev[1];
	stViConfig->astViInfo[1].stSnsInfo.s32BusId = 1;

	stViConfig->astViInfo[1].stDevInfo.ViDev = ViDev[1];
	stViConfig->astViInfo[1].stDevInfo.enWDRMode = enWDRMode;

	stViConfig->astViInfo[1].stPipeInfo.enMastPipeMode = enMastPipeMode;
	stViConfig->astViInfo[1].stPipeInfo.aPipe[0] = ViPipe[1];
	stViConfig->astViInfo[1].stPipeInfo.aPipe[1] = -1;
	stViConfig->astViInfo[1].stPipeInfo.aPipe[2] = -1;
	stViConfig->astViInfo[1].stPipeInfo.aPipe[3] = -1;

	stViConfig->astViInfo[1].stChnInfo.ViChn = ViChn[1];
	stViConfig->astViInfo[1].stChnInfo.enPixFormat = enPixFormat;
	stViConfig->astViInfo[1].stChnInfo.enDynamicRange = DYNAMIC_RANGE_SDR8;
	stViConfig->astViInfo[1].stChnInfo.enVideoFormat = VIDEO_FORMAT_LINEAR;
	stViConfig->astViInfo[1].stChnInfo.enCompressMode = enCompressMode;

	INFO_PRT("----------stViConfig.astViInfo[0].stSnsInfo.MipiDev = %d!\n", stViConfig->astViInfo[0].stSnsInfo.MipiDev);
//	INFO_PRT("----------stViConfig.astViInfo[1].stSnsInfo.MipiDev = %d!\n", stViConfig->astViInfo[1].stSnsInfo.MipiDev);

	s32Ret = SAMPLE_COMM_VI_StartVi(stViConfig);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("SAMPLE_COMM_VI_StartVi failed with %d!\n", s32Ret);
		// goto EXIT_SAMPLE_COMM_VI_StopVi;
	}
	INFO_PRT("-----------SAMPLE_COMM_VI_StartVi success! with %d!---------------\n", s32Ret);

	return s32Ret;
}

int mipi_sys_init()
{

	SIZE_S stSize;
	VB_CONFIG_S stVbConf;
	int s32Ret = HI_SUCCESS;

	s32Ret = SAMPLE_COMM_SYS_GetPicSize(PIC_1920_512, &stSize);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("SAMPLE_COMM_SYS_GetPicSize failed with %d!\n", s32Ret);
		return s32Ret;
	}

	hi_memset(&stVbConf, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
	stVbConf.u32MaxPoolCnt = VB_MAX_COMM_POOLS;

	PIXEL_FORMAT_E enPixFormat = PIXEL_FORMAT_YUV_400;
	COMPRESS_MODE_E enCompressMode = COMPRESS_MODE_NONE;
	DATA_BITWIDTH_E enBitWidth = DATA_BITWIDTH_8;

	HI_U32 u32BlkSize = 2 * COMMON_GetPicBufferSize(stSize.u32Width, stSize.u32Height, enPixFormat, enBitWidth, enCompressMode, DEFAULT_ALIGN);
	for (int i = 0; i < VB_MAX_COMM_POOLS; i++)
	{
		stVbConf.astCommPool[i].u64BlkSize = u32BlkSize;
		stVbConf.astCommPool[i].u32BlkCnt = 4; // 60;
	}

	s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("system init failed with %d!\n", s32Ret);
	}

	return s32Ret;
}



#define ENCMPMODE       COMPRESS_MODE_NONE
#define ENPIXELFORMAT   PIXEL_FORMAT_YUV_400
#define ENBITWIDTH      DATA_BITWIDTH_8


void VIDEO_FRAME_BUFFER_CALC(uint32_t u32Width, uint32_t u32Height,VB_CAL_CONFIG_S* stCalConfig){
    uint32_t u32Align = 0;
    COMMON_GetPicBufferConfig(u32Width, u32Height, ENPIXELFORMAT, ENBITWIDTH, ENCMPMODE, u32Align, stCalConfig);
}

VB_BLK VIDEO_FRAME_S_ALLOC(uint32_t u32Width, uint32_t u32Height, VIDEO_FRAME_S *frame)
{
    
    VB_CAL_CONFIG_S stCalConfig={};
    VIDEO_FRAME_BUFFER_CALC(u32Width,u32Height,&stCalConfig);

    VB_BLK VbHandle = HI_MPI_VB_GetBlock(VB_INVALID_POOLID, stCalConfig.u32VBSize, HI_NULL);

    if (VB_INVALID_HANDLE == VbHandle)
    {
        ERR_PRT("HI_MPI_VB_GetBlock failed!\n");
        return VB_INVALID_HANDLE;
    }

    // frame->u32PoolId           = HI_MPI_VB_Handle2PoolId(VbHandle);
    // frame->enModId             = HI_ID_VGS;
    frame->u32Width = u32Width;
    frame->u32Height = u32Height;
    frame->enDynamicRange = DYNAMIC_RANGE_SDR8;
    frame->enCompressMode = ENCMPMODE;
    frame->enPixelFormat = ENPIXELFORMAT;
    frame->enVideoFormat = VIDEO_FORMAT_LINEAR;
    frame->enField = VIDEO_FIELD_FRAME;
    frame->enColorGamut = COLOR_GAMUT_BT709;
    frame->u32MaxLuminance = 1200;
    frame->u32MinLuminance = 200;

    frame->u64HeaderPhyAddr[0] = HI_MPI_VB_Handle2PhysAddr(VbHandle);
    frame->u64HeaderPhyAddr[1] = frame->u64HeaderPhyAddr[0] + stCalConfig.u32HeadYSize;
    frame->u64HeaderPhyAddr[2] = frame->u64HeaderPhyAddr[1];
    frame->u64HeaderVirAddr[0] = (HI_U64)HI_MPI_SYS_MmapCache(frame->u64HeaderPhyAddr[0], stCalConfig.u32VBSize);
    frame->u64HeaderVirAddr[1] = frame->u64HeaderVirAddr[0] + stCalConfig.u32HeadYSize;
    frame->u64HeaderVirAddr[2] = frame->u64HeaderVirAddr[1];
    frame->u32HeaderStride[0] = stCalConfig.u32HeadStride;
    frame->u32HeaderStride[1] = stCalConfig.u32HeadStride;
    frame->u32HeaderStride[2] = stCalConfig.u32HeadStride;

    frame->u64PhyAddr[0] = frame->u64HeaderPhyAddr[0] + stCalConfig.u32HeadSize;
    frame->u64PhyAddr[1] = frame->u64PhyAddr[0] + stCalConfig.u32MainYSize;
    frame->u64PhyAddr[2] = frame->u64PhyAddr[1];
    frame->u64VirAddr[0] = frame->u64HeaderVirAddr[0] + stCalConfig.u32HeadSize;
    frame->u64VirAddr[1] = frame->u64VirAddr[0] + stCalConfig.u32MainYSize;
    frame->u64VirAddr[2] = frame->u64VirAddr[1];
    frame->u32Stride[0] = stCalConfig.u32MainStride;
    frame->u32Stride[1] = stCalConfig.u32MainStride;
    frame->u32Stride[2] = stCalConfig.u32MainStride;

    frame->u64ExtPhyAddr[0] = frame->u64PhyAddr[0] + stCalConfig.u32MainSize;
    frame->u64ExtPhyAddr[1] = frame->u64ExtPhyAddr[0] + stCalConfig.u32ExtYSize;
    frame->u64ExtPhyAddr[2] = frame->u64ExtPhyAddr[1];
    frame->u64ExtVirAddr[0] = frame->u64VirAddr[0] + stCalConfig.u32MainSize;
    frame->u64ExtVirAddr[1] = frame->u64ExtVirAddr[0] + stCalConfig.u32ExtYSize;
    frame->u64ExtVirAddr[2] = frame->u64ExtVirAddr[1];
    frame->u32ExtStride[0] = stCalConfig.u32ExtStride;
    frame->u32ExtStride[1] = stCalConfig.u32ExtStride;
    frame->u32ExtStride[2] = stCalConfig.u32ExtStride;

    return VbHandle;
}

int VIDEO_FRAME_S_RELEASE(VIDEO_FRAME_INFO_S *frame,VB_BLK VbHandle){

    VB_CAL_CONFIG_S stCalConfig = {};
    VIDEO_FRAME_BUFFER_CALC(frame->stVFrame.u32Width, frame->stVFrame.u32Height, &stCalConfig);
    HI_S32 s32Ret = HI_MPI_SYS_Munmap((HI_VOID *)frame->stVFrame.u64VirAddr[0], stCalConfig.u32VBSize);
    if (s32Ret != HI_SUCCESS)
    {
        ERR_PRT("error  HI_MPI_SYS_Munmap %x\n", s32Ret);
        return -1;
    }
    frame->stVFrame.u64VirAddr[0] = 0;

    s32Ret = HI_MPI_VB_ReleaseBlock(VbHandle);
    if (HI_SUCCESS != s32Ret)
    {
        ERR_PRT("HI_MPI_VB_ReleaseBlock failed, s32Ret:0x%x\n", s32Ret);
        return -1; 
    }

    return 0;
}

void y14_to_y8_hig(uint8_t *img_raw, uint8_t *img_mono8, int raw_image_size)
{
	int index = 0;
	for (int i(0); i < raw_image_size;)
	{
		// int offset = i ;
		HI_U64 u64Val = 0;
		u64Val = (img_raw[i]);
		u64Val += (HI_U32)(img_raw[i + 1]) << 8;
		u64Val += (HI_U32)(img_raw[i + 2]) << 16;
		u64Val += (HI_U32)(img_raw[i + 3]) << 24;
		u64Val += (HI_U64)(img_raw[i + 4]) << 32;
		u64Val += (HI_U64)(img_raw[i + 5]) << 40;
		u64Val += (HI_U64)(img_raw[i + 6]) << 48;
		i += 7;

		img_mono8[index++] = (u64Val & 0x3FFF) >> 6;
		img_mono8[index++] = ((u64Val >> 14) & 0x3fff) >> 6;
		img_mono8[index++] = ((u64Val >> 28) & 0x3fff) >> 6;
		img_mono8[index++] = ((u64Val >> 42) & 0x3fff) >> 6;

	}

	// static int id = 0;
	// if(id++ > 1000){
    // 	cv::Mat cvMono(720,2048,CV_8UC1,img_mono8);

	// 	char name[32] = {};

    //     snprintf(name,32,"png/img_%02d.jpg",id);
    //     cv::imwrite(name,cvMono);
	// }
}



std::atomic_bool  run_flag(false);
std::thread* thr_handle_pipe_read;

std::thread* thr_handle_vpss_vgs;

std::mutex mutex_osd_sync;
std::queue<AlgorResult>			rec_obj;
std::queue<VIDEO_FRAME_INFO_S> 	vFrame;
// AlgorResult rec_obj;
void osd_detect_update(AlgorResult& obj){
	std::lock_guard<std::mutex> lock(mutex_osd_sync);
	//INFO_PRT("insert %ld\n",obj.pts);
	rec_obj.push(obj);
}


// 从pipe中读取raw14bit数据，截取高8bit，手动发送到vpss grp
int thread_pipe_frame_send(int pipe,int grpID){
	
	int frame_id = 0;

	VIDEO_FRAME_INFO_S vFrameInfo = {};
	vFrameInfo.enModId = HI_ID_USER;

	VIDEO_FRAME_INFO_S vFrameVenc = {};
	vFrameVenc.enModId = HI_ID_USER;


	VI_PIPE_ATTR_S	pipe_attr_s = {};
	HI_S32 s32Ret = HI_MPI_VI_GetPipeAttr(pipe,&pipe_attr_s);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("error HI_MPI_VI_GetPipeAttr %x\n",s32Ret);
		return -1;
	}
	


	VB_BLK vbBlk_vpss = VIDEO_FRAME_S_ALLOC(pipe_attr_s.u32MaxW,pipe_attr_s.u32MaxH,&vFrameInfo.stVFrame);
	if(vbBlk_vpss == VB_INVALID_HANDLE){
		ERR_PRT("error VIDEO_FRAME_S_ALLOC %x\n",s32Ret);
		return -1;
	}
	vFrameInfo.u32PoolId = HI_MPI_VB_Handle2PoolId(vbBlk_vpss);

	uint8_t* mono8 = (uint8_t*)vFrameInfo.stVFrame.u64VirAddr[0];	
	
	VB_BLK vbBlk_venc = VIDEO_FRAME_S_ALLOC(pipe_attr_s.u32MaxW,pipe_attr_s.u32MaxH,&vFrameVenc.stVFrame);
	if(vbBlk_venc == VB_INVALID_HANDLE){
		ERR_PRT("error VIDEO_FRAME_S_ALLOC %x\n",s32Ret);
		return -1;
	}
	vFrameVenc.u32PoolId = HI_MPI_VB_Handle2PoolId(vbBlk_venc);
	uint8_t* venc_data = (uint8_t*)vFrameVenc.stVFrame.u64VirAddr[0];




	while(run_flag){
		VIDEO_FRAME_INFO_S pipeFrame = {};
		s32Ret = HI_MPI_VI_GetPipeFrame(pipe,&pipeFrame,2000);
		if(s32Ret != HI_SUCCESS){
			ERR_PRT("HI_MPI_VI_GetPipeFrame %x\n",s32Ret);
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
			continue;
		}

		{
		//	TIMEUSEHelper help;
			int image_size = pipeFrame.stVFrame.u32Stride[0] * pipeFrame.stVFrame.u32Height;
			HI_U8 *virAddr = (HI_U8 *)HI_MPI_SYS_MmapCache(pipeFrame.stVFrame.u64PhyAddr[0], image_size);
			//HI_U8 *virAddr = (HI_U8 *)HI_MPI_SYS_Mmap(pipeFrame.stVFrame.u64PhyAddr[0], image_size);
			if (virAddr == NULL)
			{
				ERR_PRT("error HI_MPI_SYS_MmapCache %x\n", s32Ret);

				HI_MPI_VI_ReleasePipeFrame(pipe, &pipeFrame);
				continue;
			}

			y14_to_y8_hig(virAddr, mono8, image_size);

			s32Ret = HI_MPI_SYS_Munmap(virAddr, image_size);
			if (s32Ret != HI_SUCCESS)
			{
				ERR_PRT("error HI_MPI_SYS_Munmap %x\n", s32Ret);
				HI_MPI_VI_ReleasePipeFrame(pipe, &pipeFrame);
				continue;
			}

			vFrameInfo.stVFrame.u32TimeRef = pipeFrame.stVFrame.u32TimeRef;
			vFrameInfo.stVFrame.u64PTS = pipeFrame.stVFrame.u64PTS;
			s32Ret = HI_MPI_VPSS_SendFrame(grpID, 0, &vFrameInfo, -1);
			if (s32Ret != HI_SUCCESS)
			{
				ERR_PRT("error HI_MPI_VPSS_SendFrame %x\n", s32Ret);
			}

			s32Ret = HI_MPI_VI_ReleasePipeFrame(pipe, &pipeFrame);
			if (s32Ret != HI_SUCCESS)
			{
				ERR_PRT("error HI_MPI_VI_ReleasePipeFrame %x\n", s32Ret);
			}
		}
	}


	VIDEO_FRAME_S_RELEASE(&vFrameInfo,vbBlk_vpss);
	VIDEO_FRAME_S_RELEASE(&vFrameVenc,vbBlk_venc);


	return 0;
}

// 从vpss chn中读取数据，绘制后发送rtsp流的编码器
int thread_vpss_chn_to_rtsp(int vpssGrp,int vpssChn,int vencChn){

	int ret = vpssChn_set(vpssGrp,vpssChn,PIC_1920_512,1);
    if(ret < 0){
        ERR_PRT("error vpssChn_set  %d\n",ret);
        return ret;
    }

	// 降低osd绘图通道帧率，减轻图传负载
	VPSS_CHN_ATTR_S vpss_chn_attr = {};
	HI_S32 s32Ret = HI_MPI_VPSS_GetChnAttr(vpssGrp, vpssChn, &vpss_chn_attr);
	if (s32Ret != HI_SUCCESS)
	{
		ERR_PRT("SAMPLE_COMM_VI_Bind_VPSS failed with %d!\n", s32Ret);
	}
	else
	{
		vpss_chn_attr.stFrameRate.s32SrcFrameRate = 170;
		vpss_chn_attr.stFrameRate.s32DstFrameRate = 60;

		s32Ret = HI_MPI_VPSS_SetChnAttr(vpssGrp, vpssChn, &vpss_chn_attr);
		if (s32Ret != HI_SUCCESS)
		{
			ERR_PRT("SAMPLE_COMM_VI_Bind_VPSS failed with %d!\n", s32Ret);
		}
	}

	
	AlgorResult objTemp = {};
	while (run_flag)
	{	
		VIDEO_FRAME_INFO_S video_frame;
		VIDEO_FRAME_INFO_S tFrame = {};
		ret = vpssChn_frame_get(vpssGrp, vpssChn, &tFrame, 1000);
		if (ret < 0)
		{
			ERR_PRT("error vpssChn_frame_get\n");
			continue;
		}

		 vFrame.push(tFrame);
		 if(vFrame.size() <= 4){
		 	continue;
		}

		video_frame = vFrame.front();
		vFrame.pop();

		if (!sysRunCfg.recordAlgEn) {
			if (sysRunCfg.h264Record == true) {
				s32Ret = HI_MPI_VENC_SendFrame(VENC_H264_FILE_CHN, &video_frame, 1000);
				if (s32Ret != HI_SUCCESS)
				{
					ERR_PRT("algFornt h264 error HI_MPI_VENC_SendFrame %x\n", s32Ret);
				}
			}
			
			if (sysRunCfg.jpegRecord == true) {
				s32Ret = HI_MPI_VENC_SendFrame(VENC_JPEG_FILE_CHN, &video_frame, 1000);
				if (s32Ret != HI_SUCCESS)
				{
					ERR_PRT("algFornt jpeg error HI_MPI_VENC_SendFrame %x\n", s32Ret);
				}
			}
		}

		if (sysRunCfg.enableVGS == true){
			
			
			{
				std::lock_guard<std::mutex> lock(mutex_osd_sync);
				while(rec_obj.empty() == false){
					auto &obj = rec_obj.front();
					
					if (obj.pts < video_frame.stVFrame.u64PTS){
						rec_obj.pop();
					}else{
						if(obj.pts == video_frame.stVFrame.u64PTS){
							objTemp = obj;
							rec_obj.pop();
						}
					//	INFO_PRT("obj.pts %ld, video_frame.stVFrame.u64PTS %ld\n",obj.pts , video_frame.stVFrame.u64PTS);
						break;
					}
				}
			}
		
			if(video_frame.stVFrame.u64PTS - objTemp.pts > 200*1000){
				objTemp.nums = 0;
			}
			
			vsg_task_draw_rect(&video_frame, objTemp);
		}

		s32Ret = HI_MPI_VENC_SendFrame(vencChn, &video_frame, 1000);
		if (s32Ret != HI_SUCCESS)
		{
			ERR_PRT("error HI_MPI_VENC_SendFrame %x\n", s32Ret);
		}

		if (sysRunCfg.recordAlgEn) {
			if (sysRunCfg.h264Record == true) {
				s32Ret = HI_MPI_VENC_SendFrame(VENC_H264_FILE_CHN, &video_frame, 1000);
				if (s32Ret != HI_SUCCESS)
				{
					ERR_PRT("algBack h264 error HI_MPI_VENC_SendFrame %x\n", s32Ret);
				}
			}
			
			if (sysRunCfg.jpegRecord == true) {
				s32Ret = HI_MPI_VENC_SendFrame(VENC_JPEG_FILE_CHN, &video_frame, 1000);
				if (s32Ret != HI_SUCCESS)
				{
					ERR_PRT("algBack jpeg error HI_MPI_VENC_SendFrame %x\n", s32Ret);
				}
			}
		}

		ret = vpssChn_frame_release(vpssGrp, vpssChn, &video_frame);
		if (ret < 0)
		{
			ERR_PRT("error vpssChn_frame_release\n");
		}
	}

	std::lock_guard<std::mutex> lock(mutex_osd_sync);
	while(vFrame.empty() == false){
		VIDEO_FRAME_INFO_S video_frame = vFrame.front();
		vFrame.pop();
		ret = vpssChn_frame_release(vpssGrp, vpssChn, &video_frame);
		if (ret < 0)
		{
			ERR_PRT("error vpssChn_frame_release\n");
		}
	}
}

int catpure_init()
{	

	HI_S32 s32Ret = HI_SUCCESS;
	PIC_SIZE_E 	pic_size = PIC_1920_512;
	
	DYNAMIC_RANGE_E enDynamicRange = DYNAMIC_RANGE_SDR8;
	PIXEL_FORMAT_E enPixFormat = PIXEL_FORMAT_YUV_400;//PIXEL_FORMAT_YVU_SEMIPLANAR_420;
	VIDEO_FORMAT_E enVideoFormat = VIDEO_FORMAT_LINEAR;
	COMPRESS_MODE_E enCompressMode = COMPRESS_MODE_NONE;
	
	DATA_BITWIDTH_E enBitWidth = DATA_BITWIDTH_8;
	SIZE_S stSize;
	HI_U32 u32BlkSize;

	s32Ret = mipi_sys_init();
	if (s32Ret != HI_SUCCESS) {
		SAMPLE_COMM_SYS_Exit();
		return s32Ret;
	}

	s32Ret = mipi_vi_init(&g_stViConfig);
	if (s32Ret != HI_SUCCESS) {
		SAMPLE_COMM_SYS_Exit();
		return s32Ret;
	}

	//mipi_set_pipe_dump(0);

	/************************************************
	step 5: start VPSS
	*************************************************/
	VPSS_GRP_ATTR_S stVpssGrpAttr={};
	// vpss grp for visable 1080p 
	SAMPLE_COMM_SYS_GetPicSize(pic_size, &stSize);
	stVpssGrpAttr.u32MaxW = stSize.u32Width;
	stVpssGrpAttr.u32MaxH = stSize.u32Height;
	stVpssGrpAttr.enPixelFormat = enPixFormat;
	stVpssGrpAttr.enDynamicRange = enDynamicRange;
	stVpssGrpAttr.stFrameRate.s32SrcFrameRate = VIS_FRAMERETE;
	stVpssGrpAttr.stFrameRate.s32DstFrameRate = VIS_FRAMERETE;
	s32Ret = mipi_vpss_init(&stVpssGrpAttr,VPSS_GRP_ID_HK);
	if (s32Ret != HI_SUCCESS) {
		SAMPLE_COMM_VI_StopVi(&g_stViConfig);
		SAMPLE_COMM_SYS_Exit();
		return s32Ret;
	}

	

	/************************************************
	step 6:  VI bind VPSS
	*************************************************/
	s32Ret = SAMPLE_COMM_VI_Bind_VPSS(VI_PIPE_HK, VI_CHN_HK, VPSS_GRP_ID_HK);
	if (HI_SUCCESS != s32Ret)
	{
		INFO_PRT("SAMPLE_COMM_VI_Bind_VPSS failed with %d!\n", s32Ret);
		SAMPLE_COMM_VPSS_Stop(VPSS_GRP_ID_HK, g_abChnEnable);
		SAMPLE_COMM_VI_StopVi(&g_stViConfig);
		SAMPLE_COMM_SYS_Exit();
		return s32Ret;
	}
	INFO_PRT("-----------SAMPLE_COMM_VI_Bind_VPSS success! with %d!---------------\n", s32Ret);

	VENC_PARAM_MOD_S venc_mod_params = {};
	venc_mod_params.enVencModType = MODTYPE_H264E;
	s32Ret = HI_MPI_VENC_GetModParam(&venc_mod_params);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("HI_MPI_VENC_GetModParam %x\n",s32Ret);
		return -1;
	}
	
	venc_mod_params.stH264eModParam.u32OneStreamBuffer = 1;

	s32Ret = HI_MPI_VENC_SetModParam(&venc_mod_params);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("HI_MPI_VENC_SetModParam %x\n",s32Ret);
		return -1;
	}

	mipi_venc_init_h264(VENC_H264_RTSP_CHN,pic_size);

	VENC_CHN_ATTR_S chn_attr_s = {};
	HI_MPI_VENC_GetChnAttr(VENC_H264_RTSP_CHN,&chn_attr_s);
	chn_attr_s.stRcAttr.stH264Vbr.u32MaxBitRate = 1024 * 8;
	chn_attr_s.stRcAttr.stH264Vbr.u32SrcFrameRate = VIS_FRAMERETE;
	chn_attr_s.stRcAttr.stH264Vbr.fr32DstFrameRate = VIS_FRAMERETE;

	s32Ret = HI_MPI_VENC_SetChnAttr(VENC_H264_RTSP_CHN,&chn_attr_s);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("error set VENC_H264_RTSP_CHN birate %x\n",s32Ret);
	}

	//使用一路编码用于录像
	mipi_venc_init_h264(VENC_H264_FILE_CHN, pic_size);

	VENC_CHN_ATTR_S chn_attr_s1 = {};
	HI_MPI_VENC_GetChnAttr(VENC_H264_FILE_CHN, &chn_attr_s1);
	chn_attr_s1.stRcAttr.stH264Vbr.u32MaxBitRate = 1024 * 15;
	chn_attr_s1.stRcAttr.stH264Vbr.u32SrcFrameRate = VIS_FRAMERETE;
	chn_attr_s1.stRcAttr.stH264Vbr.fr32DstFrameRate = VIS_FRAMERETE;

	s32Ret = HI_MPI_VENC_SetChnAttr(VENC_H264_FILE_CHN, &chn_attr_s1);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("error set VENC_H264_RTSP_CHN birate %x\n",s32Ret);
	}
	
	mipi_venc_init_jpeg(VENC_JPEG_FILE_CHN, pic_size);
	VENC_CHN_ATTR_S chn_attr_s2 = {};
	HI_MPI_VENC_GetChnAttr(VENC_JPEG_FILE_CHN, &chn_attr_s2);
	chn_attr_s2.stRcAttr.stMjpegCbr.u32BitRate = 1024 * 15;
	chn_attr_s2.stRcAttr.stMjpegCbr.u32SrcFrameRate = VIS_FRAMERETE;
	chn_attr_s2.stRcAttr.stMjpegCbr.fr32DstFrameRate = VIS_FRAMERETE;

	s32Ret = HI_MPI_VENC_SetChnAttr(VENC_JPEG_FILE_CHN, &chn_attr_s2);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("error set VENC_H264_RTSP_CHN birate %x\n",s32Ret);
	}

	// 绑定vpss chn 到venc
	// s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(VPSS_GRP_ID_HK,VPSS_GRP_CHN_RTSP,VENC_H264_RTSP_CHN);
	// if(s32Ret != HI_SUCCESS){
	// 	ERR_PRT("error SAMPLE_COMM_VPSS_Bind_VENC %x\n",s32Ret);
	// }


	run_flag = true;
	//thr_handle_pipe_read = new std::thread(thread_pipe_frame_send,VI_PIPE_HK,VPSS_GRP_ID_HK);

	thr_handle_vpss_vgs = new std::thread(thread_vpss_chn_to_rtsp,VPSS_GRP_ID_HK,VPSS_GRP_CHN_RTSP,VENC_H264_RTSP_CHN);

	return 0;
}

int capture_destory()
{
	run_flag = false;
	sleep(1);
	if (thr_handle_vpss_vgs->joinable()) {
		thr_handle_vpss_vgs->join();
		delete thr_handle_vpss_vgs;
		thr_handle_vpss_vgs = nullptr;
	}

	SAMPLE_COMM_VENC_Stop(VENC_H264_RTSP_CHN);
	SAMPLE_COMM_VI_UnBind_VPSS(VI_PIPE_HK, VI_CHN_HK, VPSS_GRP_ID_HK);
	SAMPLE_COMM_VPSS_Stop(VPSS_GRP_ID_HK, g_abChnEnable);
	SAMPLE_COMM_VI_StopVi(&g_stViConfig);
	SAMPLE_COMM_SYS_Exit();
	return 0;
}

void pts_sync_systime()
{
	struct timeval timenow;
	gettimeofday(&timenow,NULL);
	HI_MPI_SYS_SyncPTS(timenow.tv_sec*1000*1000+timenow.tv_usec);
}



int venc_rtsp_stream_init(int vencChn){
	

	INFO_PRT("*************************\n");


	struct timeval timenow;
	gettimeofday(&timenow,NULL);
	HI_MPI_SYS_SyncPTS(timenow.tv_sec*1000*1000+timenow.tv_usec);

	VENC_RECV_PIC_PARAM_S recv_pic_param = {-1};
	HI_S32 s32Ret = HI_MPI_VENC_StartRecvFrame(vencChn,&recv_pic_param);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("HI_MPI_VENC_StartRecvFrame %d\n",recv_pic_param);
		return s32Ret;
	}

	

	return 0;
}

int venc_rtsp_stream_off(int vencChn){
	INFO_PRT("*************************\n");
	HI_S32 s32Ret = HI_MPI_VENC_StopRecvFrame(vencChn);
    if (HI_SUCCESS != s32Ret)
    {
        ERR_PRT("HI_MPI_VENC_StopRecvPic vechn[%d] failed with %#x!\n", \
                   vencChn, s32Ret);
        return -1;
    }

	s32Ret = HI_MPI_VENC_ResetChn(vencChn);
	if(s32Ret != HI_SUCCESS){
		ERR_PRT("HI_MPI_VENC_ResetChn vechn[%d] failed with %#x!\n", \
                   vencChn, s32Ret);
        return -1;
	}    
	
	return 0;
}







int venc_rtsp_read_frame(unsigned long *pts,unsigned char* frame,unsigned int maxSize,int vencChn){
	unsigned int frame_size = 0;
	VENC_CHN_STATUS_S venc_chn_status = {};
	HI_S32 s32Ret;
	// int frame_nums = 500;
	// FILE *fp = fopen("save.264","ab+");
	// FILE *fp_del = fopen("noNal.264","ab+");
	// uint8_t *del_data = new uint8_t[1024*8*2]{};
	// while (frame_nums-- > 0)
	// {
		while (1)
		{
			s32Ret = HI_MPI_VENC_QueryStatus(vencChn, &venc_chn_status);
			if (s32Ret != HI_SUCCESS)
			{
				ERR_PRT("error HI_MPI_VENC_QueryStatus %x\n", s32Ret);
				return 0;
			}



			if(venc_chn_status.u32CurPacks > 0)
				break;

			usleep(30*1000);
			INFO_PRT("wait frame\n");
		}

		//INFO_PRT("venc_chn_status.u32CurPacks %d\n", venc_chn_status.u32CurPacks);
		if (venc_chn_status.u32CurPacks > 0)
		{
			VENC_STREAM_S venc_stream = {};
			venc_stream.u32PackCount = venc_chn_status.u32CurPacks;
			venc_stream.pstPack = (VENC_PACK_S *)malloc(sizeof(VENC_PACK_S) * venc_chn_status.u32CurPacks);
			if (venc_stream.pstPack == NULL)
			{
				ERR_PRT("error malloc VENC_PACK_S %d\n", venc_chn_status.u32CurPacks);
				free(venc_stream.pstPack);
				return 0;
			}

			s32Ret = HI_MPI_VENC_GetStream(vencChn, &venc_stream, 2000);
			if (s32Ret != HI_SUCCESS)
			{
				ERR_PRT("error HI_MPI_VENC_GetStream %x\n", s32Ret);
				free(venc_stream.pstPack);
				return 0;
			}
			
			

			for (HI_U32 i(0); i < venc_stream.u32PackCount; i++)
			{
				// send frame
				// send_frame_enc(&venc_stream, extStr);
				// fwrite(venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset,1,
				// venc_stream.pstPack[i].u32Len - venc_stream.pstPack[i].u32Offset,fp);
				
				int packet_size = venc_stream.pstPack[i].u32Len - venc_stream.pstPack[i].u32Offset;
				
				//int realSize =nal_unescape(del_data,venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset + 4,packet_size - 4);
				//int realSize =nal_unescape(frame + frame_size,venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset + 4,packet_size - 4);


				// int realSize =removeCompetition(frame + frame_size,venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset + 4,packet_size - 4);
				// if (frame_size + packet_size > maxSize)
				// {
				// 	ERR_PRT("error frame buffer is too small %d\n", maxSize);
				// 	break;
				// }
				//fwrite(del_data,1,realSize,fp_del);
				//INFO_PRT("remove nal src size %d,real size %d\n",packet_size - 4,realSize);
				if(venc_stream.pstPack[i].DataType.enH264EType == H264E_NALU_SPS){
					INFO_PRT("sps data: ");
					for(int j = 0;j < packet_size;j++){
						printf("%x ",*(venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset + j));
					}
					printf("\n");
				}

				if(venc_stream.pstPack[i].DataType.enH264EType == H264E_NALU_PPS){
					INFO_PRT("pps data: ");
					for(int j = 0;j < packet_size;j++){
						printf("%x ",*(venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset + j));
					}
					printf("\n");
				}

				memcpy(frame + frame_size, venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset, packet_size);
				frame_size += packet_size;
				
				
			}
			*pts = venc_stream.pstPack[0].u64PTS;
			s32Ret = HI_MPI_VENC_ReleaseStream(vencChn, &venc_stream);
			if (s32Ret != HI_SUCCESS)
			{
				ERR_PRT("error HI_MPI_VENC_ReleaseStream %x\n", s32Ret);
			}
			free(venc_stream.pstPack);
		}
//	}

//	fclose(fp);
//	fclose(fp_del);
//	sync();
//	exit(0);
	return frame_size;
}

void hisi_sys_release(int sig)
{
	INFO_PRT("hisi_sys_release sig %d\n",sig);
	capture_destory();
//	exit(0);
}
