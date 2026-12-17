#ifndef _SYSRUNCFG_H_
#define _SYSRUNCFG_H_
#include "jsonConf.h"

#define sysDevCfgName   "sysCfgDetect.json"
#define onvifDevCfgName "/root/raycon/hi3559Config.json"

typedef struct
{
    // 精跟坐标偏差
    int trackOffsetX;
    int trackOffsetY;

    // 偏心跟踪偏移
    int detectOffsetX;
    int detectOffsetY;

    // 转台摆扫参数
    int panLeft;
    int panRight;
    int panSpd;
    int tiltDown;
    int tiltUp;
    double tiltSpd;

    char trackBoardIP[16];

    // 调测
    bool    enableVGS;      // 绘制目标框及十字线

    // 跟踪范围设置
    float trackPanLeftLimit;
    float trackPanRightLimit;
    float trackTitleUpLimit;
    float trackTitleDownLimit;
	
	bool	h264Record 	= false;		//录像功能，启动一路h264编码
	bool	jpegRecord 	= false;
	bool	yuvRecord	= false;
	bool	recordAlgEn	= false;		//算法处理前后
}DevSysRunCfg;


void devCfgToJson(DevSysRunCfg& cfg, rapidjson::Document& jsonConf);
void devCfgFromJson(DevSysRunCfg& cfg, rapidjson::Document& jsonConf);
void genDefaultDevCfg(rapidjson::Document& jsonConf);


void onvifCfgFromJson(DevSysRunCfg& cfg, rapidjson::Document& jsonConf);

#endif