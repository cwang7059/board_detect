#ifndef __SAMPLE_COMM_H__
#define __SAMPLE_COMM_H__

#include "hi_comm_vi.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct hisi_lvds_attr_t {
    int             devno;
    int             laneid[16];
    img_rect_t      rect;

    data_type_t     dataType;       // mipi raw data bits
    PIXEL_FORMAT_E  pipePF;    // pipe 
    PIXEL_FORMAT_E  chnPF;     //  chn 
};

// devno,img_rect,input_data_type,lane_id
combo_dev_attr_t COMBO_ATTR_COMMON_LVDS =
{
    .devno = 4,                     
    .input_mode = INPUT_MODE_LVDS,
    .data_rate = MIPI_DATA_RATE_X1,
    .img_rect = {0, 0, 2048, 2048},
    {
        .lvds_attr = {
            .input_data_type = DATA_TYPE_RAW_14BIT,
            .wdr_mode        = HI_MIPI_WDR_MODE_NONE,            
            .sync_mode       = LVDS_SYNC_MODE_SOF, //LVDS_SYNC_MODE_SAV,
            .vsync_attr      = {LVDS_VSYNC_NORMAL, 0, 0},
            .fid_attr        = {LVDS_FID_NONE, HI_TRUE},
            .data_endian     = LVDS_ENDIAN_BIG,
            .sync_code_endian = LVDS_ENDIAN_BIG, 
            .lane_id = {8, 9, 10, 11, -1, -1, -1, -1,-1, -1, -1, -1,-1, -1, -1, -1 },

            .sync_code =  {
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}                               
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740} 
                },

                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740} 
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                { 
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740} 
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}
                },
                {
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740},
                    {0x2ac0, 0x2d80, 0x2000, 0x2740}         
                }
            } 
        }
    }
};


// hsync_act,vsync0_act
VI_DEV_ATTR_S DEV_ATTR_COMMON_LVDS =
{
    .enIntfMode         = VI_MODE_LVDS,  
    .enWorkMode         = VI_WORK_MODE_1Multiplex,
    .au32ComponentMask  = {0xFFFC0000,    0},//{0xFFFC0000,    0},
    .enScanMode         = VI_SCAN_PROGRESSIVE,
    .as32AdChnId        = { -1, -1, -1, -1},

    .enDataSeq          = VI_DATA_SEQ_YUYV,//VI_DATA_SEQ_UVUV,
    .stSynCfg = 
    {
        /*port_vsync   port_vsync_neg     port_hsync        port_hsync_neg        */
        VI_VSYNC_PULSE, VI_VSYNC_NEG_LOW, VI_HSYNC_VALID_SINGNAL, VI_HSYNC_NEG_HIGH, VI_VSYNC_VALID_SINGAL, VI_VSYNC_VALID_NEG_HIGH,
        /*hsync_hfb    hsync_act    hsync_hhb*/
        {
            0,            2048,        0,
            /*vsync0_vhb vsync0_act vsync0_hhb*/
            0,            2048,        0,
            /*vsync1_vhb vsync1_act vsync1_hhb*/
            0,            0,            0
        }
    },
    .enInputDataType    = VI_DATA_TYPE_RGB,// VI_DATA_TYPE_RGB,
    .bDataReverse       = HI_FALSE,
    .stSize             = {HK_CAMERA_WIDTH , HK_CAMERA_HEIGHT},
    .stBasAttr =
    {
        {
            {2048 , 2048},
        },
        {
            VI_REPHASE_MODE_NONE,
            VI_REPHASE_MODE_NONE
        }
    },
    .stWDRAttr =
    {
        WDR_MODE_NONE,
        2048
    },
    .enDataRate = DATA_RATE_X1
};


VI_PIPE_ATTR_S PIPE_ATTR_COMMON =
{
    .enPipeBypassMode = VI_PIPE_BYPASS_NONE,//VI_PIPE_BYPASS_NONE,
    .bYuvSkip = HI_FALSE,//HI_FALSE,HI_TRUE
    .bIspBypass = HI_FALSE,// HI_TRUE,//HI_FALSE,
    .u32MaxW = HK_CAMERA_WIDTH,
    .u32MaxH = HK_CAMERA_HEIGHT,
    .enPixFmt = PIXEL_FORMAT_RGB_BAYER_14BPP,//PIXEL_FORMAT_RGB_BAYER_14BPP,//PIXEL_FORMAT_RGB_BAYER_14BPP,//PIXEL_FORMAT_YUV_400,//PIXEL_FORMAT_RGB_BAYER_14BPP,//PIXEL_FORMAT_YUV_400,//PIXEL_FORMAT_YVU_SEMIPLANAR_420,//,// ,//,
    .enCompressMode = COMPRESS_MODE_NONE,
    .enBitWidth = DATA_BITWIDTH_14,//DATA_BITWIDTH_14
    .bNrEn = HI_FALSE,
    .stNrAttr =
    {
        PIXEL_FORMAT_RGB_BAYER_10BPP,//PIXEL_FORMAT_YVU_SEMIPLANAR_420,//PIXEL_FORMAT_RGB_BAYER_14BPP,//PIXEL_FORMAT_YVU_SEMIPLANAR_420,//PIXEL_FORMAT_RGB_BAYER_14BPP,//PIXEL_FORMAT_YVU_SEMIPLANAR_420,
        DATA_BITWIDTH_10 ,//DATA_BITWIDTH_14,//DATA_BITWIDTH_8,//DATA_BITWIDTH_8,//DATA_BITWIDTH_8 ,// DATA_BITWIDTH_14,
        VI_NR_REF_FROM_RFR,
        COMPRESS_MODE_NONE
    },
    .bSharpenEn = HI_FALSE,
    .stFrameRate = { -1, -1}
};

VI_CHN_ATTR_S CHN_ATTR_COMMON = 
{
    .stSize = {HK_CAMERA_WIDTH, HK_CAMERA_HEIGHT},
    .enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420,//PIXEL_FORMAT_RGB_BAYER_10BPP,//PIXEL_FORMAT_RGB_BAYER_14BPP///PIXEL_FORMAT_YVU_SEMIPLANAR_420,//,//PIXEL_FORMAT_RGB_BAYER_14BPP,//
    .enDynamicRange = DYNAMIC_RANGE_SDR8,
    .enVideoFormat = VIDEO_FORMAT_LINEAR,
    .enCompressMode = COMPRESS_MODE_NONE,
    .bMirror = HI_FALSE,      
    .bFlip = HI_FALSE,
    .u32Depth = 0,
    .stFrameRate = { -1, -1}
};

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif