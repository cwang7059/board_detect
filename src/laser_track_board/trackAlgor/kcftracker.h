#pragma once
#pragma once
#ifndef _OPENCV_KCFTRACKER_HPP_
#define _OPENCV_KCFTRACKER_HPP_
#include "tracker.h"
#include "algorBase.h"
//#include "FTDetector.h"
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

	KCFTracker(bool hog = true, bool fixed_window = true, bool multiscale = true, bool lab = true);

	// Initialize tracker 
	virtual int init(const cv::Rect &roi, cv::Mat& image);

	// Update position based on the new frame
	virtual int update(cv::Mat& image, cv::Rect& outRect);
	virtual int updateThread(cv::Mat& image, cv::Rect& outRect);
	//virtual cv::Rect updateThread(cv::Mat& image);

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
	//............. psr thread  前三帧统计一个自适应的值出来..............
	double psrThreshold = 20;
	double UpdateThreshold = 300;// 给的一个初始值，会根据前三帧进行跟新
	int countFramesPsrVal = 0;
	int countFramesThreshold = 1;
	int countFrames = 0;
	float PsrValRatio = 0.5;
	float interp_facto_ratio = 1;//因为更新的条件严格，会出现多帧更新一次，根据间隔的帧率增加更新的比例
	int NoUpdateFrame = 1;

	bool debug = false;

public:
	//封装的接口
	virtual int  Algorithm_RunCfg(DetectRect* rect, FrameInfo* = nullptr);
	virtual int  Algorithm_Init(const char* CfgPath);
	virtual int  Algorithm_DoProcess(FrameInfo* frame, AlgorObjectArray* resultIN, AlgorObjectArray* resultOUT);
	virtual int  Algorithm_DoProcess_mode(FrameInfo* frame, AlgorObjectArray* resultIN, AlgorObjectArray* resultOU, int flag = 0);
	virtual int Algorithm_Reset();
	virtual const char* Algorithm_Name();
	virtual const char* Algorithm_Version();
	void calPsrThresh(double newpsr);
	double calPSR(cv::Mat& response);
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
	int getFeatures(const cv::Mat& image, cv::Mat& outimg, cv::Mat& cutim, cv::Rect& extracted_roi, bool inithann, float scale_adjust = 1.0f);
	int getFeatures2(const cv::Mat& image, cv::Mat& outing, float scale_adjust, cv::Rect rroi, cv::Size ttmpl_sz, float sscale);
	// Initialize Hanning window. Function called only in the first frame.
	void createHanningMats();
	void executeDetect(cv::Mat z, cv::Mat image, float scale_adjust, cv::Rect rroi, cv::Size ttmpl_sz, float sscale, detectData& dd);


	// Calculate sub-pixel peak for one dimension
	float subPixelPeak(float left, float center, float right);
	double calResponeVal(cv::Mat& respone);
	int roiDetect(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi);
	int roiDetectfst(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi);
	//int roiFastDetect(cv::Mat& roiImg, std::vector<std::vector<cv::Point>>& contours);
	int singlefastFindRect(cv::Mat& gray_image, cv::Rect& outRect, bool big);
	int fastFindRect(cv::Mat& gray_image, cv::Rect& outRect);
	//int rectroidetect(cv::Mat& image, cv::Rect& outRect);
	int rectroidetect(cv::Mat& image, cv::Rect& newroi, cv::Rect& outRect);
	int detectRect(cv::Mat& image, cv::Rect& outRect);
	cv::Mat _alphaf;
	cv::Mat _prob; //fft2(y)
	cv::Mat _tmpl; //提取的特征
	cv::Mat _num;
	cv::Mat _den;
	cv::Mat _labCentroids;


private:
	int size_patch[3];
	cv::Mat hann; //汉宁窗
	cv::Size _tmpl_sz;
	float _scale;
	int _gaussian_size;
	bool _hogfeatures;
	bool _labfeatures;
	bool _useDetect = true;   // 在初始化时 
	bool _useGradientPlot = false;   //对于不太复杂的环境  使用梯度图作为特征效果会更好  但耗时会更长  

	bool _openUpdata = true;

	float contourAreaThead = 20;


	bool InitT = false;
	//int Res;//来判断函数是否执行成功



	// 精跟是全图继续一次检测  粗跟是100x100的范围内检测一次
	int CPadding = 200;
	int JPadding;   // 半张图


	bool mulitcore = false;

	int numBreakThr = 10;
	int lossnum = 0;

	cv::Ptr<cv::FastFeatureDetector> fast_s;
	cv::Ptr<cv::FastFeatureDetector> fast_b;
	cv::Ptr<cv::FastFeatureDetector> fast_m;


	// 火光标志
	bool haveFire = false;

	// detect finish is or no open track update object template
	bool openDtUpdate = false;
	// 质心 调整框
	bool CentJiustRect = true;
	//  match 
	int matchThresh = 20;
	int _matchVal = 100;
	cv::Mat _initObImg;
	cv::Rect _initRect, _initcutRect;
	// param
	int LowThreshold = 10;
	int FireTheshold = 5;
	int LowOtsuThreshold = 10;
	int MaxBinTheshold = 60;
	int MinBinTheshold = 20;
	float AspectRatioThesholdH = 8;
	float AspectRatioThesholdL = 0.4;
	float MinObAreaTheshold = 5;

	// determine whether initialization has been completed
	bool _initCompleted = false;


	// 
	bool isAttacking = false;


	bool chooseTheTargeBelow = false;

	// 识别
	int fterror = -1;
	//std::unique_ptr<FTDetector> ftdetector_;

	bool IntrudeJudgment = false;

	int imgnum = 0;



	// debug

	bool select_hand = true;
	bool whiteOb = true;

	// 重检测是否开启
	bool ReDetect = true;

	// 看一下有没有变形太多变形太多再匹配
	float CentrMaxDist = 0;

	// 这个图的中心
	int imCX = 960;
	int imCY = 256;
};




