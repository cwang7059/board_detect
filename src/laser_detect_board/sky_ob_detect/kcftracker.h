#pragma once
#pragma once
#ifndef _OPENCV_KCFTRACKER_HPP_
#define _OPENCV_KCFTRACKER_HPP_
#include "tracker.h"
#include "algorBase.h"
#endif
struct detectData
{
	cv::Point2f res;
	float scale;
	float peak_value;
	double psr;
};


class KCFTracker : public Tracker
{
public:
	// Constructor

	KCFTracker(bool hog = false, bool fixed_window = true, bool multiscale = false, bool lab = false);

	// Initialize tracker 
	virtual int init(const cv::Rect &roi, cv::Mat& image);
	virtual int init(const cv::Rect &roi, cv::Mat& image, bool useDetect);
	virtual int update(cv::Mat& image, cv::Rect& outRect);


	float interp_factor; // linear interpolation factor for adaptation
	float sigma; // gaussian kernel bandwidth
	float lambda; // regularization
	int cell_size; // HOG cell size
	int cell_sizeQ; // cell size^2, to avoid repeated operations
	float padding = 2.5; // extra area surrounding the target
	float output_sigma_factor; // bandwidth of gaussian target
	int template_size; // template size
	float scale_step; // scale step for multi-scale estimation
	float scale_weight;  // to downweight detection scores of other scales for added stability

	float PSR = 0;
	float PKVAL = 1;	
	//............. psr thread  ǰ��֡ͳ��һ������Ӧ��ֵ����..............
	double psrThreshold = 20;
	double UpdateThreshold = 300;// ����һ����ʼֵ�������ǰ��֡���и���
	int countFramesPsrVal = 0;
	int countFramesThreshold = 1;
	int countFrames = 0;
	float PsrValRatio = 0.5;
	float interp_facto_ratio = 1;//��Ϊ���µ������ϸ񣬻���ֶ�֡����һ�Σ����ݼ����֡�����Ӹ��µı���
	int NoUpdateFrame = 1;
	bool DEBUG = false;


	bool mulitcore = false;
	bool jinggen = false; // 检测时是否使用精跟的参数
	bool iniTrack = false;
	int lossnum = 0;
public:
	//��װ�Ľӿ�
	virtual int  Algorithm_RunCfg(DetectRect* rect, FrameInfo* = nullptr);
	virtual int  Algorithm_Init(const char* CfgPath);
	virtual int  Algorithm_DoProcess(FrameInfo* frame, AlgorObjectArray* resultIN, AlgorObjectArray* resultOUT);
	virtual int  Algorithm_DoProcess_mode(FrameInfo* frame, AlgorObjectArray* resultIN, AlgorObjectArray* resultOU, int flag = 0);
	virtual int Algorithm_Reset();
	virtual const char* Algorithm_Name();
	virtual const char* Algorithm_Version();
	void calPsrThresh(double newpsr);
	int detectRect(cv::Mat& image, cv::Rect& outRect);
	int roiDetectfst(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi);
protected:
	// Detect object in the current frame.
	cv::Point2f detect(cv::Mat& z, cv::Mat& x, float &peak_value, double& psr);

	// train tracker with a single image
	void train(cv::Mat& x, float train_interp_factor);

	// Evaluates a Gaussian kernel with bandwidth SIGMA for all relative shifts between input images X and Y, which must both be MxN. They must    also be periodic (ie., pre-processed with a cosine window).
	cv::Mat gaussianCorrelation(cv::Mat& x1, cv::Mat& x2);

	// Create Gaussian Peak. Function called only in the first frame.
	cv::Mat createGaussianPeak(int sizey, int sizex);

	// Obtain sub-window from image, with replication-padding and extract features
	//int getFeatures(const cv::Mat& image, cv::Mat& outimg, cv::Mat& cutim, bool inithann, float scale_adjust = 1.0f);
	int getFeatures(const cv::Mat& image, cv::Mat& outimg, cv::Mat& cutim,  bool inithann, float scale_adjust = 1.0f);
	void createHanningMats();
	//void executeDetect(cv::Mat z, cv::Mat image, float scale_adjust, cv::Rect rroi, cv::Size ttmpl_sz, float sscale, detectData& dd);


	// Calculate sub-pixel peak for one dimension
	float subPixelPeak(float left, float center, float right);
	double calResponeVal(cv::Mat& respone);
	int fastFindRect(cv::Mat& gray_image, cv::Rect& outRect);
	int rectroidetect(cv::Mat& image, cv::Rect& outRect);
	
	cv::Mat _alphaf;
	cv::Mat _prob; //fft2(y)
	cv::Mat _tmpl; //��ȡ������
	cv::Mat _num;
	cv::Mat _den;
	cv::Mat _labCentroids;
	std::vector<cv::Point> _cont;

private:
	int size_patch[3];
	cv::Mat hann; //������
	cv::Size _tmpl_sz;
	float _scale;
	int _gaussian_size;
	bool _hogfeatures;
	bool _labfeatures;
	bool _useDetect = true;   // �ڳ�ʼ��ʱ 
	bool _useGradientPlot = false;   //���ڲ�̫���ӵĻ���  ʹ���ݶ�ͼ��Ϊ����Ч�������  ����ʱ�����  

	bool _openUpdata = false;

	float contourAreaThead = 20;


	bool InitT = false;
	//int Res;//���жϺ����Ƿ�ִ�гɹ�



	// ������ȫͼ����һ�μ��  �ָ���100x100�ķ�Χ�ڼ��һ��
	int CPadding = 200;
	int JPadding;   // ����ͼ


	bool debug= false;
	

	cv::Ptr<cv::FastFeatureDetector> fast_s;
	cv::Ptr<cv::FastFeatureDetector> fast_b;
	cv::Ptr<cv::FastFeatureDetector> fast_m;

		// 火光标志
	bool haveFire = false;

	// detect finish is or no open track update object template
	bool openDtUpdate = false;

	// param
	int LowThreshold = 10;
	int ksize = 9;
	int FireTheshold = 5;
	int LowOtsuThreshold = 10;
	int MaxBinTheshold = 60;
	int MinBinTheshold = 15;
	float AspectRatioThesholdH = 8;
	float AspectRatioThesholdL = 0.3;
	float MinObAreaTheshold = 5;


		// 质心 调整框
	bool CentJiustRect = true;

		//  match 
	int matchThresh = 20;
	int _matchVal = 100;

	cv::Mat _initObImg;
	cv::Rect _initRect, _initcutRect;
};




