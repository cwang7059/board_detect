#pragma once


#ifndef _DETECTTRACK_H_
#define _DETECTTRACK_H_
#include <iostream>
#include <opencv2/opencv.hpp>
#include <time.h>
#include "threadPooling.h"
#include "kcftracker.h"
#include "CloudObjectDetector.h"
#include "track.h"

// int pixThresh = 20;//���ڴ�ֵ��Ϊ����Ŀ�� ������ͳ�� 


class DETECTTRACK
{
public:
	DETECTTRACK();// ����ִ�ж���ʱ��ʼ�� Ĭ�Ϲ��캯��
	~DETECTTRACK();// ��������

	void fast_point(cv::Mat gray);
	double fast_get_thresh(cv::Mat gray);
	std::vector<cv::KeyPoint> fast_keypoints(cv::Mat gray);
	std::vector<std::vector<cv::Point>> calculate_contours(std::vector<std::vector<cv::Point>> contours, double thr1, double thr2, cv::Mat image);
	//void get_sky_roi(cv::Mat image, std::vector<std::vector<cv::Point>>& out_contours, cv::Mat& edge_Scharr2);
	void get_sky_roi(cv::Mat image, std::vector<std::vector<cv::Point>>& out_contours, cv::Mat& edge_Scharr2, cv::Mat& tophat, std::vector<cv::KeyPoint>& keypoints);
	std::vector<cv::Rect> get_sky_ob(std::vector<std::vector<cv::Point>>& out_contours, cv::Mat& edge_Scharr, cv::Mat& maskim, std::vector<cv::KeyPoint>& keypoints, int flag);
	
	cv::Point2i track_outsky_ob(cv::Rect& rect, cv::Mat& pre_img, cv::Mat& image, int val);

	int WarningMode(cv::Mat& img, cv::Rect& inRect, std::vector<cv::Rect>& outRect, int flag,float sensorInfo[2]);

	int AutoMode(cv::Mat& img, cv::Rect& inRect, std::vector<cv::Rect>& outRect, std::vector<std::vector<cv::Point>>& filterContours,int flag,float sensorInfo[2], bool imgUsedGd);
	//int GetFilterContours(cv::Mat& img, std::vector<std::vector<cv::Point>>& filterContours);
	
	void update(cv::Mat& image, cv::Rect& outRect);
	cv::Rect  update(cv::Mat& image);
	cv::Rect  updateTwo(cv::Mat& image);
	int updateVectRec(cv::Mat& image, std::vector<cv::Rect>& OutRects);
	//cv::Rect  update(cv::Mat& image, cv::Mat& edge_Scharr2);
	double calRectDist(cv::Rect& pre_track, cv::Rect& betterob);
	float getPSR();

	cv::Rect updateTwoMode(cv::Mat& image,  cv::Rect);
	//cv::Rect updateTwoMode(cv::Mat& image, bool flag, cv::Rect);

	//void doThreadPoolWork(cv::Mat& image, cv::Mat& sobelxy, cv::Mat& edge_Scharr);
	double calculateMean(cv::Mat image);
	double calculateMean_small(cv::Mat image);
	int calImageThread(cv::Mat& img, int DownSamplingRatio);

	int DetectRoiImg(cv::Mat& image, cv::Rect& trackes, cv::Rect& outRoi);

	
	
private:
	// �������Ա����
	//CentroidTracking* centTrack_;
	//ThreadPool* pool_;// ͨ�����캯��ע������
	//KCFTracker* kcfTrack_;
	//CloudObjectDetector* detector_;
	std::unique_ptr<CentroidTracking> centTrack_;
	std::unique_ptr<ThreadPool> pool_;
	std::unique_ptr<KCFTracker> kcfTrack_;
	std::unique_ptr<CloudObjectDetector> detector_;
	
	int flag = 0;
	cv::Mat preimg;
	cv::Rect pre_track;
	cv::Point2i precentr;
	int missframe;
	int maxmissframe;
	int MissNum = 0;
	int MissNumThread = 3;

	bool NoHaveOb = true;// �Ƿ���Ŀ��  ���û��Ŀ���һ�׶�  ��Ŀ��ڶ��׶�
	int FindObNum = 0;

	cv::Ptr<cv::ORB> orb;
	cv::Ptr<cv::FastFeatureDetector> fast_small;
	cv::Ptr<cv::FastFeatureDetector> fast_big;
	std::vector<cv::Point2f> track_history;
	int threadnum = 4;
	


	// Ŀ����޶�
	double obAreaThreshS = 1;  // Ŀ����ڸ����
	double obAreaThreshM = 0.25;  // Ŀ��С����ͼ��1/4  ̫����ʲ���Ŀ��
	int frameThresh = 0; // Ҫ�ȶ�����֡����Ŀ��
	double whRatioThreshM = 4.0;//������ҪС�ڸ�ֵ
	double whRatioThreshS = 0.25;//������ҪС�ڸ�ֵ
	float calLowThreadPixThresh = 20;// �ڼ�����ֵʱ���ݶ�С�������ֵ�����أ���ͳ�ƣ�������Ϊ�������ֵ���ۿ��Ų�����  �޼�ֵ 20
	float calHighThreadPixThresh = 255;
	float circularityThresh = 0.2;

	float contourAreaThead = 5;
	// kcf
	bool HOG = false;
	bool FIXEDWINDOW = false;
	bool MULTISCALE = true;
	bool SILENT = true;
	bool LAB = false;
	float psrThread = 500; //psrֵ�������ֵ�˳�׷��

	// ȥ�� ��Ŀ��
	bool useRemoveCloud = true;

	// ��¼׷�ٺ�Ŀ�궪ʧ ת�������Ĵ���
	bool track_det_flag = false;
	int track_det_lose_num = 0;
	bool FastResize = true;
	int dowmsampling = 1;  // 1 2 3 
	// ��ͬ�汾���л�
	bool cloud = false;
	int Cerror = -1;


	int lossnum = 0;
	cv::Rect preOutObRect= cv::Rect(0,0,1,1);


	// 
	bool Golbaldetect = false;
	cv::Rect	GolbalFrameRect;
	
};




#endif