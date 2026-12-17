#ifndef _SYSRUNCFG_H_
#define _SYSRUNCFG_H_
#include "jsonConf.h"

#define sysDevCfgName   "sysCfgTrack.json"
#define onvifDevCfgName "/root/raycon/hi3559Config.json"
typedef struct
{
    // 调测参数
    bool    enableVGS;      // 绘制目标框及十字线

    // 粗跟闭环时，目标在精跟视场中偏移。原点为左顶点
    int     offsetX;
    int     offsetY;

    char    detectBoardIP[16];

	bool	h264Record = false;		//录像功能，启动一路h264编码
	bool	jpegRecord = false;
	bool	yuvRecord	= false;
	bool	recordAlgEn	= false;		//算法处理前后

    int     xTrackEccentric;
    int     yTrackEccentric;

}DevSysRunCfg;


void devCfgToJson(DevSysRunCfg& cfg, rapidjson::Document& jsonConf);
void devCfgFromJson(DevSysRunCfg& cfg, rapidjson::Document& jsonConf);
void genDefaultDevCfg(rapidjson::Document& jsonConf);
void onvifCfgFromJson(DevSysRunCfg &cfg, rapidjson::Document &jsonConf);
#endif