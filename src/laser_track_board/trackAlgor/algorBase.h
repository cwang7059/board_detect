#pragma once
#ifndef _ALGORBASE_H_
#define _ALGORBASE_H_
#include <iostream>
#include <opencv2/opencv.hpp>

struct DetectRect
{
	int x;
	int y;
	int w;
	int h;
	int id;

};
struct FrameInfo
{
	cv::Mat img;
};
struct AlgorObjectArray
{
	cv::Rect rec;
	bool lose = false;
	int id;
	float TAz,TEi;	// 转台方位俯仰·
	float miroX,miroY;		// 摆镜x,y轴偏转角
	bool isLaserAttack;		// 激光打击中
};

struct AlgorResult{
    struct DetectRect rect[16];
    int    nums;
	uint64_t 	pts;
};

class AlgorithmBase {
public:
	AlgorithmBase() {};
	virtual ~AlgorithmBase() {};


	virtual int  Algorithm_RunCfg(DetectRect* rect, FrameInfo* = nullptr) = 0;
	virtual int  Algorithm_Init(const char* CfgPath) = 0;

	virtual int  Algorithm_Reset() = 0;

	// 给一个候选框  对这个候选框进行追踪
	virtual int  Algorithm_DoProcess(FrameInfo* frame, AlgorObjectArray* resultIN, AlgorObjectArray* resultOUT) = 0;


	virtual const char* Algorithm_Name() = 0;
	virtual const char* Algorithm_Version() = 0;


};

#endif