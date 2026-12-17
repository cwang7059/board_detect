#pragma once
#ifndef _ALGOR_BASE_H_
#define _ALGOR_BASE_H_
#include <iostream>

#include "opencv2/opencv.hpp"

typedef struct DetectRect
{
	int x;
	int y;
	int w;
	int h;
	int id;

}DetectRect;

struct FrameInfo
{
	cv::Mat img;
};

#define MAX_RECT_NUM	64
typedef struct hiAlgorObjectArray
{
	int nums;
	struct DetectRect rect[MAX_RECT_NUM];
	uint64_t pts;	
}AlgorObjectArray;

class AlgorithmBase {
public:
	AlgorithmBase() {};
	virtual ~AlgorithmBase() {};

	// 只传入配置/资源文件路径，自行加载对应资源文件。按照绝对路径处理。
	virtual int  Algorithm_Init(const char* CfgPath) = 0;

	// 传入初始运行参数，例如目标跟踪框
	virtual int  Algorithm_RunCfg(struct DetectRect* rect) = 0;
	// 重置运行相关参数。
	virtual int  Algorithm_Reset() = 0;


	// 输入图片并获取处理结果
	virtual int  Algorithm_DoProcess(FrameInfo* frame, AlgorObjectArray* resultIN, AlgorObjectArray* resultOUT) = 0;

	// 算法库名称，版本号Ver.x.x
	virtual const char* Algorithm_Name() = 0;
	virtual const char* Algorithm_Version() = 0;

	//    virtual void Algorithm_NameTest(char* data,int length) = 0;    
};

//AlgorithmBase::~AlgorithmBase() {}


// typedef AlgorithmBase* (*AlgotPlugin)();

// #define Algorithm_Regist_Plugin(classname)\
// extern "C"{\
//     AlgorithmBase* Algorithm_Load_Plugin(){\
//         static classname t;\
//         return &t;\
//     }\
// }


#endif