
#ifndef _KCFTRACKER_HEADERS
#include "kcftracker.h"
#include "ffttools.h"
#include "recttools.hpp"
#include "fhog.h"
#include "labdate.h"
#include "mycommon.h"
#include<thread>
#endif



KCFTracker::KCFTracker(bool hog, bool fixed_window, bool multiscale, bool lab)
{
	// get param

	std::ifstream configFile("detect.ini");
	if (configFile.is_open()) {
		std::string fileLine;
		while (std::getline(configFile,fileLine))
		{
			//std::cout << "fileLine::" << fileLine << std::endl;
			std::istringstream iss(fileLine);
			std::string key, value;
			if (std::getline(iss, key, '=') && std::getline(iss, value))
			{

				if (key == "LowOtsuThreshold")
				{
					try
					{
						LowOtsuThreshold = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "LowOtsuThreshold 参数异常" << e.what() << '\n';
					}
				}
				if (key == "MaxBinTheshold")
				{
					try
					{
						MaxBinTheshold = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "MaxBinTheshold 参数异常" << e.what() << '\n';
					}
				}
				if (key == "MinBinTheshold")
				{
					try
					{
						MinBinTheshold = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "MinBinTheshold 参数异常" << e.what() << '\n';
					}
				}
				if (key == "AspectRatioThesholdH")
				{
					try
					{
						AspectRatioThesholdH = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "AspectRatioThesholdH 参数异常" << e.what() << '\n';
					}
				}
				if (key == "AspectRatioThesholdL")
				{
					try
					{
						AspectRatioThesholdL = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "AspectRatioThesholdL 参数异常" << e.what() << '\n';
					}
				}
				if (key == "MinObAreaTheshold")
				{
					try
					{
						MinObAreaTheshold = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "MinObAreaTheshold 参数异常" << e.what() << '\n';
					}
				}
			}
		}
	}

//std::cout << "LowOtsuThreshold::" << LowOtsuThreshold << std::endl;
//std::cout << "MaxBinTheshold::" << MaxBinTheshold << std::endl;
//std::cout << "MinBinTheshold::" << MinBinTheshold << std::endl;
//std::cout << "AspectRatioThesholdH::" << AspectRatioThesholdH << std::endl;
//std::cout << "AspectRatioThesholdL::" << AspectRatioThesholdL << std::endl;
//std::cout << "MinObAreaTheshold::" << MinObAreaTheshold << std::endl;


	// Parameters equal in all cases
	lambda = 0.0001;
	padding = 2.5;//2.5;
	//output_sigma_factor = 0.1;
	output_sigma_factor = 0.125;

	fast_b = cv::FastFeatureDetector::create(30, true, cv::FastFeatureDetector::TYPE_9_16);
	fast_m = cv::FastFeatureDetector::create(20, true, cv::FastFeatureDetector::TYPE_7_12);
	fast_s = cv::FastFeatureDetector::create(10, true, cv::FastFeatureDetector::TYPE_9_16);
	////std::cout << "hog::" << hog << "fixed_window::" << fixed_window << "multiscale::" << multiscale << "lab::" << lab << std::endl;
	if (hog) {    // HOG
		// VOT
		interp_factor = 0.012;
		sigma = 0.6;
		// TPAMI
		//interp_factor = 0.02;
		//sigma = 0.5; 
		cell_size = 4;
		_hogfeatures = true;

		if (lab) {
			interp_factor = 0.005;
			sigma = 0.4;
			//output_sigma_factor = 0.025;
			output_sigma_factor = 0.1;

			_labfeatures = true;
			_labCentroids = cv::Mat(nClusters, 3, CV_32FC1, &data);
			cell_sizeQ = cell_size * cell_size;
		}
		else {
			_labfeatures = false;
		}
	}
	else {   // RAW
		if (_openUpdata) {

			interp_factor = 0.012;// 0.012;
		}
		else {
			interp_factor = 0;
		}
		////std::cout << "interp_factor::" << interp_factor << std::endl;
		sigma = 0.6;
		cell_size = 1;
		_hogfeatures = false;

		if (lab) {
			printf("Lab features are only used with HOG features.\n");
			_labfeatures = false;
		}
	}


	if (multiscale) { // multiscale
		template_size = 64; //96;
		//template_size = 100;
		scale_step = 1.05;
		scale_weight = 0.95;
		if (!fixed_window) {
			//printf("Multiscale does not support non-fixed window.\n");
			fixed_window = true;
		}
	}
	else if (fixed_window) {  // fit correction without multiscale
		template_size = 64;
		//template_size = 100;
		scale_step = 1;
	}
	else {
		template_size = 1;
		scale_step = 1;
	}
}



// Initialize tracker 
int KCFTracker::init(const cv::Rect &roi, cv::Mat& image)
{
	////std::cout<<"....................................init............................................."<<std::endl;
	////std::cout<<"roi::"<<roi<<std::endl;
	iniTrack = true;
	if (roi.width < 0 || roi.height < 0) {
		return -1;
	}
	_roi = roi;
	cv::Rect outroi, inRoi;
	int Res;
	inRoi = roi;
	if (_useDetect) {

		Res = roiDetectfst(image, inRoi, outroi);
		if (Res == -1) {
			return -1;
		}
		else {
			_roi.x = outroi.x - 3;
			_roi.y = outroi.y - 3;
			_roi.width = outroi.width + 6;
			_roi.height = outroi.height + 6;
		}

		//cv::Mat img3;
		//img3 = image.clone();
		//cv::rectangle(img3, _roi, (0, 0, 0), 1);
		//cv::imshow("usedateimage", img3);
		//cv::waitKey(10);
	}


	////std::cout << "_roi::" << _roi << std::endl;

	cv::Mat cutim;
	Res = getFeatures(image, _tmpl,cutim, 1);//ֻ�е�һ�γ�ʼ����ʱ�򣬵ڶ����ββ�Ϊ1���Ե�һ֡�������к�����ƽ��
	if (Res == -1) {
		return -1;
	}
	_prob = createGaussianPeak(size_patch[0], size_patch[1]);//������˹�壬ֻ�е�һ֡���õ�
	_alphaf = cv::Mat(size_patch[0], size_patch[1], CV_32FC2, float(0));////alphaf��ʼ��
	//_num = cv::Mat(size_patch[0], size_patch[1], CV_32FC2, float(0));
	//_den = cv::Mat(size_patch[0], size_patch[1], CV_32FC2, float(0));
	train(_tmpl, 1.0); // train with initial frame

	iniTrack = false;
	////std::cout<<"roi:1:"<<_roi<<std::endl;
	////std::cout<<"....................................init end............................................."<<std::endl;
	return 0;
}

int KCFTracker::init(const cv::Rect &roi, cv::Mat& image, bool useDetect)
{

	iniTrack = true;
	if (roi.width < 0 || roi.height < 0) {
		return -1;
	}
	_roi = roi;
	cv::Rect outroi, inRoi;
	int Res;
	inRoi = roi;
	if (useDetect) {
		////std::cout<<"inRoi:::"<<inRoi<<std::endl;
		Res = roiDetectfst(image, inRoi, outroi);
		if (Res == -1) {
			return -1;
		}
		else {
			_roi.x = outroi.x - 3;
			_roi.y = outroi.y - 3;
			_roi.width = outroi.width + 6;
			_roi.height = outroi.height + 6;
		}
	}


	////std::cout << "_roi::" << _roi << std::endl;

	cv::Mat cutim;
	Res = getFeatures(image, _tmpl,cutim, 1);//ֻ�е�һ�γ�ʼ����ʱ�򣬵ڶ����ββ�Ϊ1���Ե�һ֡�������к�����ƽ��
	if (Res == -1) {
		return -1;
	}
	_prob = createGaussianPeak(size_patch[0], size_patch[1]);//������˹�壬ֻ�е�һ֡���õ�
	_alphaf = cv::Mat(size_patch[0], size_patch[1], CV_32FC2, float(0));////alphaf��ʼ��
	//_num = cv::Mat(size_patch[0], size_patch[1], CV_32FC2, float(0));
	//_den = cv::Mat(size_patch[0], size_patch[1], CV_32FC2, float(0));
	train(_tmpl, 1.0); // train with initial frame
	iniTrack = false;
	return 0;
}


int KCFTracker::roiDetectfst(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi) {
	int Res = -1;
	cv::Rect newroi;
	cv::Mat im = image.clone();
	////std::cout << "roiDetectfst roi::" << roi << std::endl;
	Res = RectTools::paddRoi(image, roi, newroi, 1);
	if (Res == -1) {
		////std::cout << "....paddRoi -1...." << std::endl;
		return -1;
	}
	auto t0 = std::chrono::high_resolution_clock::now();
	cv::Rect boundingRect, fastOutRect;
	std::vector<cv::Rect> boundingRects;
	cv::Mat roiimg,cimg;
	cimg = image.clone();
	try
	{
		roiimg = cimg(newroi);
	}
	catch(const std::exception& e)
	{
		return -1;
	}


	
	Res = rectroidetect(roiimg, fastOutRect);
	

	if (Res == -1) {
		return -1;
	}
	else
	{
		// ӳ���ԭͼ
		outroi.x = fastOutRect.x + newroi.x ;
		outroi.y = fastOutRect.y + newroi.y ;
		outroi.width = fastOutRect.width ;
		outroi.height = fastOutRect.height;

		////std::cout<<"outroi::"<<outroi<<std::endl;
		return 0;
	}

}



int KCFTracker::rectroidetect(cv::Mat& image, cv::Rect& outRect) {
	cv::medianBlur(image, image, 3);  
	int sca = 1;
	int fastFlag = 0;
	cv::Mat reimg, blurimage;
	int height = image.rows / sca;
	int width = image.cols / sca;
	cv::resize(image, reimg, cv::Size(width, height));
	std::vector<cv::KeyPoint> keypoints;
	fast_b->detect(reimg, keypoints);
	if (keypoints.empty()) {
		//std::cout << "...............fast m................" << std::endl;
		fastFlag = 1;
		fast_m->detect(reimg, keypoints);
		if (keypoints.empty()) {
			//std::cout << "...............fast s................" << std::endl;
			fastFlag = 2;
			fast_s->detect(reimg, keypoints);
			if (keypoints.empty()) {
				//std::cout << "...............fast 2 s................" << std::endl;
				sca = 2;
				height = image.rows / sca;
				width = image.cols / sca;
				cv::resize(image, reimg, cv::Size(width, height));
				fastFlag = 3;
				fast_s->detect(reimg, keypoints);
				if (keypoints.empty()) {
					//std::cout << "...............fast 4 s................" << std::endl;
					fastFlag = 4;
					sca = 4;
					height = image.rows / sca;
					width = image.cols / sca;
					cv::resize(image, reimg, cv::Size(width, height));
					fast_s->detect(reimg, keypoints);
				}
			}
		}
	}



	//cv::medianBlur(reimg, reimg, 3);  //精跟
	TopHat(reimg, blurimage);//

	//求梯度
	cv::Mat scharrx, scharry, edge_Scharr;
	computeSobelX(blurimage, scharrx);
	computeSobelY(blurimage, scharry);
	cv::addWeighted(scharrx, 0.5, scharry, 0.5, 0, edge_Scharr);
	double minVal, maxVal;
	cv::Point minLoc, maxLoc;
	cv::minMaxLoc(edge_Scharr, &minVal, &maxVal, &minLoc, &maxLoc);
	cv::Mat binImg, maskimg, dilbinimg, dimaskImg, closeimg;
	float a = myOtsu(edge_Scharr, LowOtsuThreshold, 255);

	if (a == -1) {
		//std::cout << "...........no have ob........" << std::endl;
		return -1;
	}

	if (fastFlag == 0) {
		a = a - 20;
	}
	else if (fastFlag == 1)
	{
		a = a - 15;
	}
	else if (fastFlag == 2)
	{
		a = a - 0;
	}
	else if (fastFlag == 3)
	{
		a = a - 0;
	}
	else if (fastFlag == 4)
	{
		a = a - 0;
	}


	if (a < MinBinTheshold)a = MinBinTheshold;
	if (a > MaxBinTheshold)a = MaxBinTheshold;

	cv::threshold(edge_Scharr, binImg, a, 255, cv::THRESH_BINARY);
	int ksize = 9;// int(9 / sca);
	cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(ksize, ksize));
	cv::morphologyEx(binImg, closeimg, cv::MORPH_CLOSE, kernel1);
	std::vector<std::vector<cv::Point>> contours3;
	std::vector<std::vector<cv::Point>> candcontours3;
	std::vector<std::vector<cv::Point>> lastcontours3;
	std::vector<cv::Rect> lastpoints;
	cv::findContours(closeimg, contours3, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

	// 面对无关键点时，却有明显轮廓的情况下 比较糊的情况会出现这种情况 大而糊的目标 没有角点却有明显轮廓
	if (keypoints.empty() && contours3.size() == 1) {

		cv::Rect oneRect = cv::boundingRect(contours3[0]);

		float oneArea = oneRect.width * oneRect.height;
		if (oneArea > 50) {
			outRect.x = oneRect.x*sca;
			outRect.y = oneRect.y*sca;
			outRect.width = oneRect.width*sca;
			outRect.height = oneRect.height*sca;
			return 0;
		}
		else
		{
			return -1;
		}

	}   
	if (keypoints.empty()) {
		//std::cout << "...............keypoints -1.............." << std::endl;
		
		// //std::cout << "keypoints::" << keypoints.size() << std::endl;
		// //std::cout << "sca::" << sca << std::endl;
		// cv::Mat fim = reimg.clone();
		// cv::Mat img_fast;
		// cv::drawKeypoints(fim, keypoints, img_fast, cv::Scalar(0, 0, 0));
		// cv::imwrite("debug/keypointsimg_fast.jpg", img_fast);
		return-1;
	}
	// 筛角点
	std::vector<cv::Point> candkeypoints;

	for (auto kpt : keypoints) {
		cv::Point pt;
		//pt.x = kpt.pt.x *sca;
		//pt.y = kpt.pt.y *sca;
		pt.x = kpt.pt.x;
		pt.y = kpt.pt.y;
		int pixval = blurimage.at<uchar>(pt);
		////std::cout << "pixval::" << pixval << std::endl;
		float response = kpt.response;
		if (response > 10) {
			candkeypoints.push_back(pt);
		}
	}
	if (candkeypoints.empty()) {
		//std::cout << "...........no candkeypoints.........." << std::endl;
		return -1;
	}


	if (contours3.empty()) {
		//std::cout << "...........no contours.........." << std::endl;
		return -1;
	}

	if (!contours3.empty()) {
		for (auto cont : contours3) {
			if (cont.size() < 2)continue;
			for (auto pt : candkeypoints) {
				float disval = cv::pointPolygonTest(cont, pt, false);
				if (disval >= 0) {
					candcontours3.push_back(cont);
					break;
				}
			}
		}

		if (candcontours3.empty()) {
			//std::cout << "contours3::" << contours3.size() << std::endl;
			//std::cout << "keypoints::" << keypoints.size() << std::endl;
			//std::cout << "............candcontours3 -1..............." << std::endl;
			//std::cout << "sca::" << sca << std::endl;

			// cv::Mat fim = reimg.clone();
			// cv::Mat img_fast;
			// cv::drawKeypoints(fim, keypoints, img_fast, cv::Scalar(0, 0, 0));
			// cv::imwrite("debug/candcontours3img_fast.jpg", img_fast);

			return -1;
		}

		cv::Mat	drawimg = image.clone();
		for (auto ccont : candcontours3) {
			float ccarea = cv::contourArea(ccont);
			cv::Rect crect = cv::boundingRect(ccont);
			int width = crect.width;
			int height = crect.height;
			float aspectRatio = static_cast<float>(width) / height;
			float rectArea = width * height;
	
			// 计算最小面积外接矩形
			cv::RotatedRect minRect = cv::minAreaRect(ccont);
			float minRectwidth = minRect.size.width;
			float minRectheight = minRect.size.height;
			float minRectArea = minRectwidth * minRectheight;

			if (rectArea > (ccarea*4)) {
				//std::cout << "ccarea  -1 ::" << ccarea << "   rectArea::" << rectArea << std::endl;
				continue;

			}

			if (rectArea > (minRectArea*2)) {
				//std::cout << "minRectArea  -1 ::" << minRectArea << "   minRectArea::" << rectArea << std::endl;
				continue;

			}
			if (minRectArea < (MinObAreaTheshold / sca)) {
				//std::cout << "ccarea <5  -1  ::" << minRectArea << std::endl;
				continue;

			}

			if (aspectRatio > AspectRatioThesholdH || aspectRatio < AspectRatioThesholdL) {
				//std::cout << "   aspectRatio  -1    " << aspectRatio << std::endl;
				continue;
			}
			lastcontours3.push_back(ccont);
		
		}


		if (lastcontours3.empty()) {
			//std::cout << "............lastcontours3 -1..............." << std::endl;


			// cv::Mat fim = reimg.clone();
			// cv::Mat img_fast;
			// cv::drawKeypoints(fim, keypoints, img_fast, cv::Scalar(0, 0, 0));
			// cv::imwrite("debug/lastcontours3img_fast.jpg", img_fast);

			// cv::imwrite("debug/blurimage.jpg", blurimage);
			// cv::imwrite("debug/edge_Scharr.jpg", edge_Scharr);
			// cv::imwrite("debug/binImg.jpg", binImg);
			return -1;
		}
		// 第一次选择距离中心近的  后面选择与上一个目标相似度大的
		float cx = width / 2;
		float cy = height / 2;


		float mindist = 10000;
		std::vector<cv::Point> maxCont;
		cv::Rect maxrect, nRect;
		float CentrMaxDist = 0;

		iniTrack = true;
		if (iniTrack)
		{

			for (auto lcont : lastcontours3) {
				cv::Rect crect = cv::boundingRect(lcont);
				// 1. 修订框
				cv::Moments M = cv::moments(lcont);
				int mcx = static_cast<int>(M.m10 / M.m00);
				int mcy = static_cast<int>(M.m01 / M.m00);

				int x1 = crect.x;
				int y1 = crect.y;
				int x2 = crect.x + crect.width;
				int y2 = crect.y + crect.height;

				int minw = 0, minh = 0;
				int disx1 = std::abs(x1 - mcx);
				int disx2 = std::abs(x2 - mcx);

				int disy1 = std::abs(y1 - mcy);
				int disy2 = std::abs(y2 - mcy);

				if (disx1 < disx2) {
					minw = disx1;
				}
				else
				{
					minw = disx2;
				}
				if (disy1 < disy2) {
					minh = disy1;
				}
				else
				{
					minh = disy2;
				}

				// 左右上下偏离太多
				CentrMaxDist = std::abs(disx1 - disx2) + std::abs(disy1 - disy2);

				nRect.x = mcx - minw;
				nRect.y = mcy - minh;
				int width = nRect.width = minw * 2;
				int height = nRect.height = minh * 2;
				

				// 2. 计算距离中心的距离
				float bcx = nRect.x + nRect.width / 2;
				float bcy = nRect.y + nRect.height / 2;

				float d = std::abs(bcx - cx) + std::abs(bcy - cy);

				if (d < mindist)
				{
					mindist = d;
					maxrect = nRect;
					maxCont = lcont;
				}
			}
			//outRect = maxrect;
			outRect.x = maxrect.x*sca;
			outRect.y = maxrect.y*sca;
			outRect.width = maxrect.width*sca;
			outRect.height = maxrect.height*sca;

		}
		else {
			float mindiscont = 1000;
			std::vector<cv::Point> lastCont;
			for (auto cont : lastcontours3) {
				float contdis = cv::matchShapes(cont, _cont, cv::CONTOURS_MATCH_I1, 0.0);
				if (contdis < mindiscont) {
					mindiscont = contdis;
					lastCont = cont;
				}

			}
			maxrect = cv::boundingRect(lastCont);
			outRect.x = maxrect.x*sca;
			outRect.y = maxrect.y*sca;
			outRect.width = maxrect.width*sca;
			outRect.height = maxrect.height*sca;


		}
		return 0;
	}
	return 0;
}



// Update position based on the new frame
int KCFTracker::update(cv::Mat& image, cv::Rect& outRect)
{
	
	////std::cout<<"....................................update............................................."<<std::endl;
	////std::cout<<"_roi::"<<_roi<<std::endl;
	////std::cout << "...............updata............." << std::endl;
	if (_roi.x + _roi.width <= 0) _roi.x = -_roi.width + 1;
	if (_roi.y + _roi.height <= 0) _roi.y = -_roi.height + 1;
	if (_roi.x >= image.cols - 1) _roi.x = image.cols - 2;
	if (_roi.y >= image.rows - 1) _roi.y = image.rows - 2;

	int brx = _roi.x + _roi.width;
	int bry = _roi.y + _roi.height;
	if (_roi.width < 1 || _roi.height < 1 || brx<1 || bry<1 || _roi.x>image.cols || _roi.y>image.rows) {
		return -1;
	}

	float cx = _roi.x + _roi.width / 2.0f;//���ĵ�
	float cy = _roi.y + _roi.height / 2.0f;


	float peak_value;
	double psrv;
	cv::Mat featImg, cutim, cutimBin;
	int Res = getFeatures(image, featImg,cutim, 0, 1.0f);
	if (Res == -1) {
		return -1;
	}
	cv::Point2f res = detect(_tmpl, featImg, peak_value, psrv);//��ȡresponse��λ��



	// .............................判断时否是火 高亮 255  
	std::vector<std::vector<cv::Point>> contoursCut;
	cv::threshold(cutim, cutimBin, 245, 1, cv::THRESH_BINARY);
	cv::Scalar pixSum = cv::sum(cutimBin);
	float blackPixNum = pixSum[0];
	if (blackPixNum > 10) {
		haveFire = true;
	}
	else
	{
		haveFire = false;
	}
	// .............................判断时否是火

	scale_step = 1;
	//�����߶ȱ仯�����
	if (scale_step != 1) {
		// Test at a smaller _scale
		float new_peak_value;

		Res = getFeatures(image, featImg,cutim, 0, 1.0f / scale_step);
		if (Res == -1) {
			return -1;
		}
		cv::Point2f new_res = detect(_tmpl, featImg, new_peak_value, psrv);
		//update roi and other parameter ����roi���������
		if (scale_weight * new_peak_value > peak_value) {
			res = new_res;
			peak_value = new_peak_value;
			_scale /= scale_step;
			_roi.width /= scale_step;
			_roi.height /= scale_step;
		}

		// Test at a bigger _scale
		Res = getFeatures(image, featImg, cutim,0, scale_step);
		if (Res == -1) {
			return -1;
		}
		new_res = detect(_tmpl, featImg, new_peak_value, psrv);

		if (scale_weight * new_peak_value > peak_value) {
			res = new_res;
			peak_value = new_peak_value;
			_scale *= scale_step;
			_roi.width *= scale_step;
			_roi.height *= scale_step;
		}
	}


	////std::cout << "psr::" << PSR << std::endl;
	////std::cout << "UpdateThreshold::" << UpdateThreshold << std::endl;
	calPsrThresh(PSR);

	if (PSR < UpdateThreshold || PKVAL < 0.7 || haveFire) {

		cv::Rect fastOutRect, preRoi;
		preRoi = _roi;

		cv::Rect newroi;
		newroi.x = preRoi.x - 100;
		newroi.y = preRoi.y - 60;
		newroi.width = preRoi.width + 200;
		newroi.height = preRoi.height + 120;

		int Res = roiDetectfst(image, newroi, fastOutRect);

		if (Res == -1) {
			return -1;
		}
		else {
			// ���ĵ�+ԭ���Ŀ���
			outRect.x = fastOutRect.x - 3;
			outRect.y = fastOutRect.y - 3;
			outRect.width = fastOutRect.width + 6;
			outRect.height = fastOutRect.height + 6;
			_roi = outRect;
			return 0;
		}
	}



	// Adjust by cell size and _scale ????????????cell size????????????????????
	_roi.x = cx - _roi.width / 2.0f + ((float)res.x * cell_size * _scale);
	_roi.y = cy - _roi.height / 2.0f + ((float)res.y * cell_size * _scale);
	//�����߽�����
	if (_roi.x >= image.cols - 1) _roi.x = image.cols - 1;
	if (_roi.y >= image.rows - 1) _roi.y = image.rows - 1;
	if (_roi.x + _roi.width <= 0) _roi.x = -_roi.width + 2;
	if (_roi.y + _roi.height <= 0) _roi.y = -_roi.height + 2;

	//assert(_roi.width >= 0 && _roi.height >= 0);
	if (_roi.width < 0 || _roi.height < 0) {
		return -1;
	}



	//����õ�roi�µ�λ��֮��������ѵ���õ�����˲���
	cv::Mat x;
	Res = getFeatures(image, x, cutim,0);//��ȡ�µ�roi����
	train(x, interp_factor);//ѵ���õ��µ��˲���
	////std::cout << "_roi::" << _roi << std::endl;

	// 
	outRect = _roi;
	////std::cout<<"outRect::"<<outRect<<std::endl;
	////std::cout<<"....................................update end............................................."<<std::endl;
	return 0;
}

// Detect object in the current frame.
cv::Point2f KCFTracker::detect(cv::Mat& z, cv::Mat& x, float &peak_value, double& psr)
{
	using namespace FFTTools;



	cv::Mat k = gaussianCorrelation(x, z);//���������
	cv::Mat res = (real(fftd(complexMultiplication(_alphaf, fftd(k)), true)));//���response
	//cv::imshow("res", res);
	psr = calResponeVal(res);

	//minMaxLoc only accepts doubles for the peak, and integer points for the coordinates
	cv::Point2i pi;//�����Ӧresponse���ֵ���ڵ�λ��
	double pv;//pv�����Ӧresponse���ֵ
	//�ҵ�������������/��Сֵ���˴�Ѱ�����ֵ��pv������ֵ��pi������ֵ���ڵ�λ��
	cv::minMaxLoc(res, NULL, &pv, NULL, &pi);
	peak_value = (float)pv;
	PKVAL = peak_value;
	//subpixel peak estimation, coordinates will be non-integer
	cv::Point2f p((float)pi.x, (float)pi.y);
	//
	//target location is at the maximum response. we must take into
	//account the fact that, if the target doesn't move, the peak
	//will appear at the top - left corner, not at the center(this is
	//discussed in the paper).the responses wrap around cyclically.
	if (pi.x > 0 && pi.x < res.cols - 1) {
		p.x += subPixelPeak(res.at<float>(pi.y, pi.x - 1), peak_value, res.at<float>(pi.y, pi.x + 1));
	}

	if (pi.y > 0 && pi.y < res.rows - 1) {
		p.y += subPixelPeak(res.at<float>(pi.y - 1, pi.x), peak_value, res.at<float>(pi.y + 1, pi.x));
	}

	p.x -= (res.cols) / 2;
	p.y -= (res.rows) / 2;

	return p; //responses�����Ӧ��Ӧ��Ŀ��λ��
}

// train tracker with a single image
void KCFTracker::train(cv::Mat& x, float train_interp_factor)
{
	using namespace FFTTools;

	cv::Mat k = gaussianCorrelation(x, x);
	cv::Mat alphaf = complexDivision(_prob, (fftd(k) + lambda));

	_tmpl = (1 - train_interp_factor) * _tmpl + (train_interp_factor)* x;
	_alphaf = (1 - train_interp_factor) * _alphaf + (train_interp_factor)* alphaf;


	/*cv::Mat kf = fftd(gaussianCorrelation(x, x));
	cv::Mat num = complexMultiplication(kf, _prob);
	cv::Mat den = complexMultiplication(kf, kf + lambda);

	_tmpl = (1 - train_interp_factor) * _tmpl + (train_interp_factor) * x;
	_num = (1 - train_interp_factor) * _num + (train_interp_factor) * num;
	_den = (1 - train_interp_factor) * _den + (train_interp_factor) * den;

	_alphaf = complexDivision(_num, _den);*/

}

// Evaluates a Gaussian kernel with bandwidth SIGMA for all relative shifts between input images X and Y, 
// which must both be MxN. They must    also be periodic (ie., pre-processed with a cosine window).
cv::Mat KCFTracker::gaussianCorrelation(cv::Mat& x1, cv::Mat& x2)
{
	using namespace FFTTools;
	cv::Mat c = cv::Mat(cv::Size(size_patch[1], size_patch[0]), CV_32F, cv::Scalar(0));
	// HOG features
	if (_hogfeatures) {
		cv::Mat caux;
		cv::Mat x1aux;
		cv::Mat x2aux;
		for (int i = 0; i < size_patch[2]; i++) {
			x1aux = x1.row(i);   // Procedure do deal with cv::Mat multichannel bug
			x1aux = x1aux.reshape(1, size_patch[0]);
			x2aux = x2.row(i).reshape(1, size_patch[0]);
			cv::mulSpectrums(fftd(x1aux), fftd(x2aux), caux, 0, true);
			caux = fftd(caux, true);
			rearrange(caux);
			caux.convertTo(caux, CV_32F);
			c = c + real(caux);
		}
	}
	// Gray features
	else {
		cv::mulSpectrums(fftd(x1), fftd(x2), c, 0, true);
		c = fftd(c, true);
		rearrange(c);
		c = real(c);
	}
	cv::Mat d;
	cv::max(((cv::sum(x1.mul(x1))[0] + cv::sum(x2.mul(x2))[0]) - 2. * c) / (size_patch[0] * size_patch[1] * size_patch[2]), 0, d);

	cv::Mat k;
	cv::exp((-d / (sigma * sigma)), k);
	return k;
}

// Create Gaussian Peak. Function called only in the first frame.
cv::Mat KCFTracker::createGaussianPeak(int sizey, int sizex)
{
	cv::Mat_<float> res(sizey, sizex);

	int syh = (sizey) / 2;
	int sxh = (sizex) / 2;
	////std::cout << "padding:::" << padding << std::endl;
	float output_sigma = std::sqrt((float)sizex * sizey) / padding * output_sigma_factor;//0.125
	float mult = -0.5 / (output_sigma * output_sigma);

	for (int i = 0; i < sizey; i++)
		for (int j = 0; j < sizex; j++)
		{
			int ih = i - syh;
			int jh = j - sxh;
			res(i, j) = std::exp(mult * (float)(ih * ih + jh * jh));
		}
	return FFTTools::fftd(res);
}

// Obtain sub-window from image, with replication-padding and extract features
//                             image, 0, 1.0f
int KCFTracker::getFeatures(const cv::Mat& image, cv::Mat& outimg,cv::Mat& cutim, bool inithann, float scale_adjust)
{
	cv::Rect extracted_roi;

	float cx = _roi.x + _roi.width / 2;
	float cy = _roi.y + _roi.height / 2;

	if (inithann) {//������??????

		int padded_w = _roi.width * padding;
		int padded_h = _roi.height * padding;

		if (template_size > 1) {  // Fit largest dimension to the given template size
			if (padded_w >= padded_h)  //fit to width
				_scale = padded_w / (float)template_size;
			else
				_scale = padded_h / (float)template_size;

			_tmpl_sz.width = padded_w / _scale;
			_tmpl_sz.height = padded_h / _scale;
		}
		else {  //No template size given, use ROI size
			_tmpl_sz.width = padded_w;
			_tmpl_sz.height = padded_h;
			_scale = 1;
		}

		if (_hogfeatures) {
			// Round to cell size and also make it even
			_tmpl_sz.width = (((int)(_tmpl_sz.width / (2 * cell_size))) * 2 * cell_size) + cell_size * 2;
			_tmpl_sz.height = (((int)(_tmpl_sz.height / (2 * cell_size))) * 2 * cell_size) + cell_size * 2;
		}
		else {  //Make number of pixels even (helps with some logic involving half-dimensions)
			_tmpl_sz.width = (_tmpl_sz.width / 2) * 2;
			_tmpl_sz.height = (_tmpl_sz.height / 2) * 2;
		}
	}

	extracted_roi.width = scale_adjust * _scale * _tmpl_sz.width;
	extracted_roi.height = scale_adjust * _scale * _tmpl_sz.height;


	// center roi with new size
	extracted_roi.x = cx - extracted_roi.width / 2;
	extracted_roi.y = cy - extracted_roi.height / 2;
	int btx = extracted_roi.x + extracted_roi.width;
	int bty = extracted_roi.y + extracted_roi.height;

	////std::cout << "extracted_roi::" << extracted_roi << std::endl;

	cv::Mat FeaturesMap;
	// �ڱ�֡�л�ȡǰһ֡Ŀ��λ�õ��Ӵ���
	cv::Mat z;
	//int Res = RectTools::subwindow(image, z, extracted_roi, cv::BORDER_REPLICATE);
	int Res;
	if (extracted_roi.x <= 0 || extracted_roi.y <= 0 || btx >= image.cols || bty >= image.rows) {
		Res = RectTools::subwindow(image, z, extracted_roi, 0);
	}
	else
	{
		Res = RectTools::subwindow(image, z, extracted_roi, cv::BORDER_REPLICATE);
	}
	if (Res == -1) {
		return -1;
	}

	////std::cout << "z::" << z.cols << ";" << z.rows << std::endl;
	//cv::imshow("z", z);
	//cv::waitKey(10);
	//Ȼ��Ҫ��z��ȡ������Ȼ���ٵ�Ƶ����������˲�������أ��õ�response֮������µ�Ŀ��λ��

	if (z.cols != _tmpl_sz.width || z.rows != _tmpl_sz.height) {
		cv::resize(z, z, _tmpl_sz);
	}
	cutim = z;

	//cv::waitKey(0);
	FeaturesMap = RectTools::getGrayImage(z);
	FeaturesMap -= (float) 0.5; // In Paper;
	size_patch[0] = z.rows;
	size_patch[1] = z.cols;
	size_patch[2] = 1;
	//}

	if (inithann) {//ֻ���ڵ�һ֡��ʱ��Ż��õ�������/��ʼ�� ������
		createHanningMats();
	}
	FeaturesMap = hann.mul(FeaturesMap);//�����뺺������ˣ���ƽ������
	//return FeaturesMap; //��󷵻ص����뺺������˺�Ľ��������������Ҫ����������˲��������

	outimg = FeaturesMap;
	return 0;

}

// Initialize Hanning window. Function called only in the first frame.
void KCFTracker::createHanningMats()
{
	cv::Mat hann1t = cv::Mat(cv::Size(size_patch[1], 1), CV_32F, cv::Scalar(0));
	cv::Mat hann2t = cv::Mat(cv::Size(1, size_patch[0]), CV_32F, cv::Scalar(0));

	for (int i = 0; i < hann1t.cols; i++)
		hann1t.at<float >(0, i) = 0.5 * (1 - std::cos(2 * 3.14159265358979323846 * i / (hann1t.cols - 1)));
	for (int i = 0; i < hann2t.rows; i++)
		hann2t.at<float >(i, 0) = 0.5 * (1 - std::cos(2 * 3.14159265358979323846 * i / (hann2t.rows - 1)));

	cv::Mat hann2d = hann2t * hann1t;
	// HOG features
	if (_hogfeatures) {
		cv::Mat hann1d = hann2d.reshape(1, 1); // Procedure do deal with cv::Mat multichannel bug

		hann = cv::Mat(cv::Size(size_patch[0] * size_patch[1], size_patch[2]), CV_32F, cv::Scalar(0));
		for (int i = 0; i < size_patch[2]; i++) {
			for (int j = 0; j < size_patch[0] * size_patch[1]; j++) {
				hann.at<float>(i, j) = hann1d.at<float>(0, j);
			}
		}
	}
	// Gray features
	else {
		hann = hann2d;
	}
}
void KCFTracker::calPsrThresh(double newpsr) {

	// ����Ӧ����sprֵ
	if (countFrames < countFramesThreshold) {
		countFramesPsrVal += newpsr;
		countFrames += 1;
	}
	if (countFrames == countFramesThreshold) {
		UpdateThreshold = (countFramesPsrVal / countFrames)* PsrValRatio;
		//////std::cout<<"UpdateThreshold::"<< UpdateThreshold <<std::endl;
		countFrames += 1;
	}
}
double KCFTracker::calResponeVal(cv::Mat& respone) {
	// �ȷŴ� �ڼ���psrֵ

	cv::Mat outimg;
	std::vector<std::vector<cv::Point>> outContours;
	double minVal, maxVal;
	cv::Point2i piMax, piMin;

	cv::minMaxLoc(respone, &minVal, &maxVal, &piMin, &piMax);
	////std::cout << "minVal::" << minVal << "; maxVal::" << maxVal << std::endl;




	int topLeftX, topLeftY, bottomRightX, bottomRightY;
	topLeftX = piMax.x - 3;
	topLeftY = piMax.y - 3;
	bottomRightX = piMax.x + 3;
	bottomRightY = piMax.y + 3;
	// �������������
	if (topLeftX < 0)topLeftX = 0;
	if (topLeftY < 0)topLeftY = 0;
	if (bottomRightX > respone.rows)bottomRightX = respone.rows;
	if (bottomRightY > respone.cols)bottomRightY = respone.cols;

	// ���ܱߵķ���ֵȡ����
	float responeNoZeroSum = 0, responeMean = 0, responeVariance = 0, responeStddev;
	float preventZero = 0.00005;
	int responeValNum = 0;
	for (int i = 0; i < respone.rows; ++i) {
		for (int j = 0; j < respone.cols; ++j) {
			// �����ĵ���������
			if (i > topLeftX && i < topLeftY && j>bottomRightX && j < bottomRightY) {
				continue;
			}
			// ����Ӧֵ��������
			else {
				float val = respone.at<float>(i, j);
				if (val > 0) {
					responeValNum += 1;
					responeNoZeroSum += val;

				}
			}
		}
	}
	// ���ֵ

	responeMean = responeNoZeroSum / (responeValNum + preventZero);
	// �󷽲�
	float squareSum = 0, apceSum = 0;
	for (int i = 0; i < respone.rows; ++i) {
		for (int j = 0; j < respone.cols; ++j) {
			// �����ĵ���������
			float val2 = respone.at<float>(i, j);
			apceSum += (val2 - minVal);

			if (i > topLeftX && i < topLeftY && j>bottomRightX && j < bottomRightY) {
				continue;
			}
			// ����Ӧֵ��������
			else {
				if (val2 > 0) {
					squareSum = (val2 - responeMean) * (val2 - responeMean);

				}
			}
		}
	}
	responeVariance = squareSum / (responeValNum + preventZero);
	responeStddev = std::sqrt(responeVariance);
	////std::cout << "responeStddev::" << responeStddev << std::endl;
	// ����psrֵ
	float psr, APCE;

	psr = (maxVal - responeMean) / (responeStddev + preventZero);

	PSR = psr;
	////std::cout << "...............................................psr::" << psr << std::endl;
	APCE = (maxVal - minVal) / (apceSum + preventZero);
	////std::cout << "...............................................APCE::" << APCE << std::endl;


	return psr;
}
// Calculate sub-pixel peak for one dimension
float KCFTracker::subPixelPeak(float left, float center, float right)
{
	float divisor = 2 * center - right - left;
	//divisor = 0.28 0.35 0.27 0.37 0.30 0.33 0.24 0.38
	//printf("%f \n", divisor);
	if (divisor == 0)
		return 0;

	return 0.5 * (right - left) / divisor;
}

int KCFTracker::Algorithm_Reset() {
	return 0;
}
const char *KCFTracker::Algorithm_Name()
{

	return "MyAlgorithm";
}

const char *KCFTracker::Algorithm_Version()
{

	return "Ver.1.0";
}
int KCFTracker::Algorithm_Init(const char *CfgPath)
{

	return 0;
}
int KCFTracker::Algorithm_RunCfg(DetectRect *rect, FrameInfo *frame)
{

	cv::Rect roi;
	roi.x = rect->x;
	roi.y = rect->y;
	roi.width = rect->w;
	roi.height = rect->h;
	cv::Mat image, imin;
	image = frame->img;
	if (_useGradientPlot) {
		cv::Mat scharrx, scharry, edge_Scharr;
		std::thread threadX(computeScharrX, std::ref(image), std::ref(scharrx));
		std::thread threadY(computeScharrY, std::ref(image), std::ref(scharry));
		threadX.join();
		threadY.join();
		edge_Scharr = scharrx + scharry;
		imin = edge_Scharr;
	}
	else {
		imin = image;
	}

	int Res = init(roi, imin);
	if (Res == -1) {
		////std::cout << "...fail init, please again....." << std::endl;
		return -1;
	}
	else {
		return 0;
	}


}
int KCFTracker::Algorithm_DoProcess(FrameInfo *frame, AlgorObjectArray *resultIN, AlgorObjectArray *resultOUT)
{
	cv::Mat image, imin;

	image = frame->img;
	cv::Rect resroi;
	int w = image.cols;
	int h = image.rows;
	if (_useGradientPlot) {
		cv::Mat scharrx, scharry, edge_Scharr;
		std::thread threadX(computeScharrX, std::ref(image), std::ref(scharrx));
		std::thread threadY(computeScharrY, std::ref(image), std::ref(scharry));
		threadX.join();
		threadY.join();
		edge_Scharr = scharrx + scharry;
		imin = edge_Scharr;
	}
	else {
		imin = image;
	}



	//int Res = update(image, resroi);
	int Res = update(image, resroi);
	if (Res == -1) {
		return -1;
	}
	////std::cout << "resroi::" << resroi << std::endl;

	if (PSR < 20) {
		return -1;
	}



	resultOUT->rec = resroi;

	return 0;
}

int KCFTracker::Algorithm_DoProcess_mode(FrameInfo* frame, AlgorObjectArray *resultIN, AlgorObjectArray *resultOUT, int flag) {

	cv::Mat image;
	cv::Rect inRect, outroi;
	int Res = -1;
	// 1. ȡͼ ��
	image = frame->img;
	int w = image.cols;
	int h = image.rows;
	// 2.flag 0 ��ʼ��

	if (flag == 0) {
		inRect = resultIN->rec;
		if (inRect.width > w || inRect.height > h) {

			return -1;
		}

		Res = init(inRect, image);
		if (Res == -1) {
			//std::cout << "...fail init, please again....." << std::endl;
			return -1;
		}
		else {
			InitT = true;
			return 0;
		}
		if (PSR < 20) {
			return -1;
		}

	}
	else if (flag == 1)
	{

		if (InitT) {
			if (_roi.width > w || _roi.height > h) {
				InitT = false;// 
				return -1;
			}

			cv::Rect resroi;
			Res = update(image, resroi);
			if (Res == -1) {
				lossnum += 1;
				//std::cout<<"loss num::"<<lossnum<<std::endl;
				if (lossnum == 10) {
					lossnum = 0;
					return -1;
				}
				else
				{
					resultOUT->rec = _roi;
					return 0;
				}
			}
			else {
				lossnum = 0;
				resultOUT->rec = resroi;
				return 0;
			}
		}
		else
		{

			return -1;
		}
	}
	else if (flag == 2) {
		return 0;
	}
	else
	{
		return -1;
	}

}
