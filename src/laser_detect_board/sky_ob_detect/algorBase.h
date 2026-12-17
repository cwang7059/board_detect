#pragma once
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
	bool GlobalDetect;
};


#define MAX_RECT_NUM	64
typedef struct hiAlgorObjectArray
{
	int nums;
	struct DetectRect rect[MAX_RECT_NUM];
	uint64_t pts;
	cv::Rect rec;
	bool lose = false;
	int id;
	int trackMode;
}AlgorObjectArray;

struct AlgorResult {
	struct DetectRect rect[16];
	int    nums;
};

class AlgorithmBase {
public:
	AlgorithmBase() {};
	virtual ~AlgorithmBase() {};


	virtual int  Algorithm_RunCfg(DetectRect* rect, FrameInfo* = nullptr) = 0;
	virtual int  Algorithm_Init(const char* CfgPath) = 0;

	virtual int  Algorithm_Reset() = 0;

	// ��һ����ѡ��  �������ѡ�����׷��
	virtual int  Algorithm_DoProcess(FrameInfo* frame, AlgorObjectArray* resultIN, AlgorObjectArray* resultOUT) = 0;


	virtual const char* Algorithm_Name() = 0;
	virtual const char* Algorithm_Version() = 0;


};

#endif