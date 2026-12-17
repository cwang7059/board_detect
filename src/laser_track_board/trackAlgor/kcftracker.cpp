
#ifndef _KCFTRACKER_HEADERS
#include "kcftracker.h"
#include "ffttools.h"
#include "recttools.hpp"
#include "fhog.h"
#include "labdate.h"
#include"trackcommon.h"
#include<thread>
#endif


KCFTracker::KCFTracker(bool hog, bool fixed_window, bool multiscale, bool lab) //:
	//ftdetector_(std::make_unique<FTDetector>(fterror))

{
	std::ifstream configFile("track.ini");
	if (configFile.is_open()) {
		std::string fileLine;
		while (std::getline(configFile, fileLine))
		{
			//std::cout << "fileLine::" << fileLine << std::endl;
			std::istringstream iss(fileLine);
			std::string key, value;
			if (std::getline(iss, key, '=') && std::getline(iss, value))
			{
				if (key == "LowThreshold")
				{
					try
					{
						LowThreshold = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "LowThreshold 参数异常" << e.what() << '\n';
					}
				}
				if (key == "FireTheshold")
				{
					try
					{
						FireTheshold = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "FireTheshold 参数异常" << e.what() << '\n';
					}
				}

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

				if (key == "chooseTheTargeBelow")
				{
					try
					{
						chooseTheTargeBelow = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "chooseTheTargeBelow 参数异常" << e.what() << '\n';
					}
				}
				if (key == "IntrudeJudgment")
				{
					try
					{
						IntrudeJudgment = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						std::cerr << "IntrudeJudgment 参数异常" << e.what() << '\n';
					}
				}

			}
		}
	}
	//std::cout << "LowThreshold::" << LowThreshold << std::endl;
	//std::cout << "FireTheshold::" << FireTheshold << std::endl;
	//std::cout << "LowOtsuThreshold::" << LowOtsuThreshold << std::endl;
	//std::cout << "MaxBinTheshold::" << MaxBinTheshold << std::endl;
	//std::cout << "MinBinTheshold::" << MinBinTheshold << std::endl;
	//std::cout << "AspectRatioThesholdH::" << AspectRatioThesholdH << std::endl;
	//std::cout << "AspectRatioThesholdL::" << AspectRatioThesholdL << std::endl;
	//std::cout << "MinObAreaTheshold::" << MinObAreaTheshold << std::endl;
	//std::cout << "chooseTheTargeBelow::" << chooseTheTargeBelow << std::endl;
	//std::cout << "IntrudeJudgment::" << IntrudeJudgment << std::endl;

	// Parameters equal in all cases
	lambda = 0.0001;
	//padding = 5;//2.5;
	//output_sigma_factor = 0.1;
	output_sigma_factor = 0.125;

	fast_b = cv::FastFeatureDetector::create(30, true, cv::FastFeatureDetector::TYPE_9_16);
	fast_m = cv::FastFeatureDetector::create(20, true, cv::FastFeatureDetector::TYPE_7_12);
	fast_s = cv::FastFeatureDetector::create(8, true, cv::FastFeatureDetector::TYPE_9_16);
	//std::cout << "hog::" << hog << "fixed_window::" << fixed_window << "multiscale::" << multiscale << "lab::" << lab << std::endl;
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
		//std::cout << "interp_factor::" << interp_factor << std::endl;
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

int KCFTracker::rectroidetect(cv::Mat& image,cv::Rect& newroi, cv::Rect& outRect) {
	cv::medianBlur(image, image, 3);  //精跟
	int sca;
	int fastk = 30;
	cv::Mat reimg, blurimage;
	std::vector<cv::KeyPoint> keypoints;
	sca = 2;
	int height = image.rows / sca;
	int width = image.cols / sca;
	cv::resize(image, reimg, cv::Size(width, height));
	fast_b->detect(reimg, keypoints);
	if (keypoints.empty()) {
		sca = 4;
		int height = image.rows / sca;
		int width = image.cols / sca;
		cv::resize(image, reimg, cv::Size(width, height));
		fast_b->detect(reimg, keypoints);
		////std::cout << "..............2............" << sca << std::endl;
		if (keypoints.empty()) {
			fastk = 15;
			////std::cout << "..............3............" << sca << std::endl;
			fast_m->detect(reimg, keypoints);
			if (keypoints.empty()) {
				fastk = 10;
				/////std::cout << "..............4............" << sca << std::endl;
				fast_s->detect(reimg, keypoints);
			}
		}

	}


	//求梯度
	cv::Mat scharrx, scharry, edge_Scharr;
	computeSobelX(reimg, scharrx);
	computeSobelY(reimg, scharry);
	cv::addWeighted(scharrx, 0.5, scharry, 0.5, 0, edge_Scharr);
	double minVal, maxVal;
	cv::Point minLoc, maxLoc;
	cv::minMaxLoc(edge_Scharr, &minVal, &maxVal, &minLoc, &maxLoc);
	cv::Mat binImg, maskimg, dilbinimg, dimaskImg;
	float myOtsua = myOtsu(edge_Scharr, fastk, 90);
	if (myOtsua == -1) {
		//std::cout << "...........no have ob........" << std::endl;
		return -1;
	}


	// 筛角点
	std::vector<cv::Point> candkeypoints;
	float minResponse = 0;
	float minFastPixVal = 255;
	for (auto kpt : keypoints) {
		cv::Point pt;
		//pt.x = kpt.pt.x *sca;
		//pt.y = kpt.pt.y *sca;
		pt.x = kpt.pt.x;
		pt.y = kpt.pt.y;

		float response = kpt.response;
		float pixval = reimg.at<uchar>(pt);
		if (response > 15) {
			candkeypoints.push_back(pt);
		}
	}

	if (candkeypoints.empty()) {
	//	//std::cout << "...................... candkeypoints -1 ....................." << std::endl;
		return -1;
	}

	int kszie = 15;

	float a = myOtsua - 20;
	if (a < MinBinTheshold)a = MinBinTheshold;
	if (a > MaxBinTheshold)a = MaxBinTheshold;
	if (sca == 2) {
		kszie = 15;
	}
	else
	{
		kszie = 9;
	}

	cv::threshold(edge_Scharr, binImg, a, 255, cv::THRESH_BINARY);
	cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(kszie, kszie));
	cv::morphologyEx(binImg, dilbinimg, cv::MORPH_CLOSE, kernel1);
	std::vector<std::vector<cv::Point>> contours3;
	std::vector<std::vector<cv::Point>> candcontours3;
	std::vector<std::vector<cv::Point>> lastcontours3;
	cv::findContours(dilbinimg, contours3, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	if (keypoints.empty() && contours3.size() == 1) {

		cv::Rect oneRect = cv::boundingRect(contours3[0]);
		outRect.x = oneRect.x*sca;
		outRect.y = oneRect.y*sca;
		outRect.width = oneRect.width*sca;
		outRect.height = oneRect.height*sca;
		float onearea = outRect.width * outRect.height;
		if (onearea > 50) {
			return 0;
		}
		else {
			return -1;
		}

	}
	if (keypoints.empty()) {
		//std::cout << "..........keypoints.empty().........." << std::endl;
		return -1;
	}


	if (contours3.empty()) {
		//std::cout << "...........no contours.........." << std::endl;
		return -1;
	}

	if (!contours3.empty()) {
		for (auto cont : contours3) {
			if (cont.size() < 3)continue;
			for (auto pt : candkeypoints) {

				double distance = cv::pointPolygonTest(cont, pt, true);
				if (distance >= -5) {
					candcontours3.push_back(cont);
					break;
				}
			}
		}

		if (candcontours3.empty()) {
			//std::cout << "...........candcontours3 -1.........." << std::endl;
			return -1;
		}

		for (auto ccont : candcontours3) {
			float ccarea = cv::contourArea(ccont);
			cv::Rect crect = cv::boundingRect(ccont);
			int width = crect.width;
			int height = crect.height;
			float aspectRatio = static_cast<float>(width) / height;
			float rectArea = width * height;
			if (rectArea > (ccarea * 4)) {
				//std::cout << "................. rectArea > (ccarea * 4) ..............." << std::endl;
				continue;
			}
			if (ccarea < (MinObAreaTheshold / sca)) {
				//std::cout << "................. ccarea < 100 / sca ..............." << std::endl;
				continue;  // 精跟 10 粗跟2
			}
			if (aspectRatio > AspectRatioThesholdH || aspectRatio < AspectRatioThesholdL) {
				//std::cout << "................. aspectRatio > 8 || aspectRatio < 0.4 ..............." << std::endl;
				continue;
			}
			lastcontours3.push_back(ccont);
		}
		if (lastcontours3.empty()) {
			//std::cout << "...........lastcontours3 -1.........." << std::endl;
			return -1;
		}


		float maxdist = 0;
		cv::Rect maxrect, nRect,reviRect;
		float maxdiat = 0;
		CentrMaxDist = 0;
		std::vector<cv::Point> bestcont;
		for (auto lcont : lastcontours3) {
			float ccarea = cv::contourArea(lcont);
			nRect = cv::boundingRect(lcont);
			// 选择框的依据 chooseTheTargeBelow 选择靠近下面的  否则选择最大的
			if (chooseTheTargeBelow) {
				int nry = nRect.y;
				if (nry > maxdist) {
					maxdist = nry;
					maxrect = nRect;
					bestcont = lcont;
				}

			}
			else {
				// 否则选择最大的
				if (ccarea > maxdist) {
					maxdist = ccarea;
					maxrect = nRect;
					bestcont = lcont;
				}

			}


		}

		int cvl;
		if (CentJiustRect) {
			int R = UseMonCentJiustRect(bestcont, _initRect, reviRect,cvl,5);

			// 如果修正后距离距离图的中心点近就直接输出
			cv::Rect cjRect;
			cjRect.x = reviRect.x*sca;
			cjRect.y = reviRect.y*sca;
			cjRect.width = reviRect.width*sca;
			cjRect.height = reviRect.height*sca;
			int cjrx = newroi.x + cjRect.x + cjRect.width / 2.0; //在原图的中心点
			int cjry = newroi.y + cjRect.y + cjRect.height / 2.0;
			int ccxvl = std::abs(cjrx - imCX);
			int ccyvl = std::abs(cjry - imCY);
			// //std::cout << "cjrx::" << cjrx << ";" << " cjry::" << cjry << std::endl;
			// //std::cout << "ccxvl::" << ccxvl << ";" << " ccyvl::" << ccyvl << std::endl;
			if (ccxvl < 5 && ccyvl < 5) {
				outRect = cjRect;
				return 0;
			}
		}

		// 如果修正后

		cv::Rect RectInImage;
		RectInImage.x = maxrect.x*sca;
		RectInImage.y = maxrect.y*sca;
		RectInImage.width = maxrect.width*sca;
		RectInImage.height = maxrect.height*sca;

		//cv::rectangle(image, RectInImage, (255, 0, 0), 1);
		//cv::imshow("image0", image);
		//cv::waitKey(10);
		if (!_initCompleted) {
			//std::cout << "..............._initCompleted is false ..............." << std::endl;
			outRect = RectInImage;
			return 0;
		}

		// 没有火光的情况下或者激光打击时
		if(!isAttacking  || !haveFire){
		// 在非打击状态不进行匹配
			outRect = RectInImage;
			return 0;

		}
		else {

				// 匹配
				//std::cout << " ............. pipei ..............." << std::endl;
				cv::Mat resizedImage, tem, resizetem;
				int newWidth = _initObImg.cols / 2;
				int newHeight = _initObImg.rows / 2;
				if (RectInImage.x < 0 || RectInImage.width <= 0 || RectInImage.height <= 0 || RectInImage.y < 0) {
					outRect = RectInImage;
					return 0;
				}
				cv::resize(_initObImg, resizedImage, cv::Size(newWidth, newHeight));
				try
				{
					tem = image(RectInImage);
				}
				catch (const std::exception&)
				{
					////std::cout<<"............................2.........................."<<std::endl;
					outRect = RectInImage;
					return 0;
				}

				int tw = tem.cols / 2;
				int th = tem.rows / 2;
				cv::resize(tem, resizetem, cv::Size(tw, th));
				////std::cout<<"............................3.........................."<<std::endl;

				cv::Point pt1, pt2, rept1, rept2, inImangePt1;
				auto tt0 = std::chrono::high_resolution_clock::now();
				double matchVal;
				int Res = matchTemp(resizedImage, resizetem, rept1, rept2, matchVal);
				if (Res == -1) {
					outRect = RectInImage;
					return 0;
				}
				if (matchVal < 0.95) {
					outRect = RectInImage;
					return 0;
				}
				if (matchVal < 0.8) {
					return -1;
				}

				auto tt1 = std::chrono::high_resolution_clock::now();
				auto tuseTime = std::chrono::duration_cast<std::chrono::microseconds>(tt1 - tt0);
				//std::cout << "matchTemp use time:" << tuseTime.count() << std::endl;

				// 映射原图 还原框
				pt1 = rept1 * 2;
				pt2 = rept2 * 2;
				// 计算与原图中框的距离，再映射回原框
				// pt1 要在原框内
				//cv::Mat oim = _initObImg.clone();
				//cv::circle(oim, pt1, 3, cv::Scalar(0, 0, 255), -1);
				//cv::imshow("oim", oim);
				//cv::waitKey(10);
				inImangePt1.x = _initcutRect.x + pt1.x;
				inImangePt1.y = _initcutRect.y + pt1.y;

				if (isPointInRect(pt1, _initRect)) {
					int rdx = pt1.x - _initRect.x;
					int rdy = pt1.y - _initRect.y;

					cv::Rect matRectIntem, matRectInImage;
					matRectIntem.x = pt2.x - rdx;
					matRectIntem.y = pt2.y - rdy;
					matRectIntem.width = _initRect.width;
					matRectIntem.height = _initRect.height;
					//cv::rectangle(tem, matRectIntem, (255, 0, 0), 1);
					//cv::imshow("tem", tem);
					//cv::waitKey(10);


					matRectInImage.x = matRectIntem.x + RectInImage.x;
					matRectInImage.y = matRectIntem.y + RectInImage.y;
					matRectInImage.width = _initRect.width;
					matRectInImage.height = _initRect.height;
					//cv::rectangle(image, matRectInImage, (255, 0, 0), 1);
					//cv::imshow("image", image);
					//cv::waitKey(10);

					double calIou = computeIoU(RectInImage, matRectInImage);
					if (isRectInRect(matRectInImage, RectInImage, 10) || calIou > 0.7) {
						outRect = matRectInImage;
					}
					else
					{
						outRect = RectInImage;
					}
				}
				else
				{
					outRect = RectInImage;
				}
			

		}



		return 0;
	}
	return 0;
}

int KCFTracker::detectRect(cv::Mat& image, cv::Rect& outRect) {
	if (_roi.x + _roi.width <= 0) _roi.x = -_roi.width + 1;
	if (_roi.y + _roi.height <= 0) _roi.y = -_roi.height + 1;
	if (_roi.x >= image.cols - 1) _roi.x = image.cols - 2;
	if (_roi.y >= image.rows - 1) _roi.y = image.rows - 2;

	int brx = _roi.x + _roi.width;
	int bry = _roi.y + _roi.height;
	if (_roi.width < 1 || _roi.height < 1 || brx<1 || bry<1 || _roi.x>image.cols || _roi.y>image.rows) {
		return -1;
	}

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


int KCFTracker::singlefastFindRect(cv::Mat& gray_image, cv::Rect& outRect, bool big) {
	int Res = 0;

	int height = gray_image.rows;
	int width = gray_image.cols;
	int areaThread = 0.9*height*width;
	std::vector<cv::KeyPoint> keypoints;
	if (big) {
		fast_b->detect(gray_image, keypoints);
	}
	else {
		fast_s->detect(gray_image, keypoints);
	}

	if (keypoints.size() > 10000) {
		//std::cout << "......fast error......." << std::endl;
		return -1;
	}
	if (keypoints.empty()) {
		//std::cout << "...keypoints -1...." << std::endl;

		return -1;
	}


	cv::Mat markedImage(height, width, CV_8UC1, cv::Scalar(0));
	cv::Point2f minkpt;
	float minval = 255;
	float minrespone = 0;
	for (auto kpt : keypoints) {
		cv::Point2f pt, minpt;

		pt = kpt.pt;
		cv::Rect roi(pt.x - 1, pt.y - 1, 3, 3);
		cv::Mat window = gray_image(roi);

		double pixval;
		cv::minMaxLoc(window, &pixval);
		if (pixval < 20)continue;
		float respone = kpt.response;
		if (pixval < minval) {
			minkpt = pt;
			minval = pixval;
			minrespone = respone;
		}

	}
	////std::cout << "minval::" << minval << "  minrespone::" << minrespone << std::endl;
	int lastrespone;
	if (minrespone > 40) {
		lastrespone = 40;
	}
	else {
		lastrespone = minrespone * 1.0;
	}

	markConnectedPoints(gray_image, markedImage, minkpt, lastrespone);

	std::vector<std::vector<cv::Point>> contours;
	cv::Mat binImg;

	cv::findContours(markedImage, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	if (debug) {
		cv::imwrite("markedImage.jpg", markedImage);
	}

	float prearea = (_roi.width*_roi.height) *1.5;
	if (contours.empty()) {
		return -1;
	}
	else {


		if (contours.size() == 1) {

			cv::Rect rect = cv::boundingRect(contours[0]);
			float valarea = rect.width *rect.height;
			if (valarea > areaThread)return -1;
			if (valarea < 2)return -1;
			if (valarea > prearea) return -1;
			outRect = rect;
			return 0;
		}
		else
		{
			int cx = width / 2;
			int cy = height / 2;
			int mindist = width * height;

			cv::Rect centRect;
			for (auto cont : contours) {
				cv::Rect rect = cv::boundingRect(cont);
				if (rect.width *rect.height < 3) continue;

				float valarea = cv::contourArea(cont);
				if (valarea > areaThread)continue;
				int bcx = rect.x + rect.width / 2;
				int bcy = rect.y + rect.height / 2;
				if (valarea > prearea) continue;
				int dist = std::abs(bcx - cx) + std::abs(bcy - cy);
				if (dist < mindist && valarea>2) {
					mindist = dist;
					centRect = rect;

				}
			}
			if (centRect.empty()) {
				// 使用小的respone再搜索一次
				lastrespone = lastrespone = minrespone * 0.5;
				markConnectedPoints(gray_image, markedImage, minkpt, lastrespone);

				cv::findContours(markedImage, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
				if (contours.empty()) {
					////std::cout << "...contours2  -1...." << std::endl;
					return -1;
				}
				else
				{
					for (auto cont : contours) {
						cv::Rect rect = cv::boundingRect(cont);
						if (rect.width *rect.height < 3) continue;
						float valarea = cv::contourArea(cont);
						int bcx = rect.x + rect.width / 2;
						int bcy = rect.y + rect.height / 2;

						int dist = std::abs(valarea - prearea);
						if (dist < mindist && valarea < prearea  && valarea>2) {
							mindist = dist;
							centRect = rect;
						}
					}

					if (centRect.empty()) {
						////std::cout << "...centRect  -1...." << std::endl;
						return-1;
					}
				}
			}
			outRect = centRect;
		}
	}
	return 0;
}


int KCFTracker::fastFindRect(cv::Mat& gray_image, cv::Rect& outRect) {
	std::vector<cv::KeyPoint> keypoints;
	fast_b->detect(gray_image, keypoints);
	//cv::FAST(gray_image, keypoints, 30);
	if (keypoints.empty()) {
		fast_s->detect(gray_image, keypoints);
		//如果还为空，在这里添加一个轮廓检测

	}
	if (keypoints.size() > 10000) {
		//std::cout << "......fast error......." << std::endl;
		return -1;
	}
	if (keypoints.empty()) {
		//std::cout << "...keypoints -1...." << std::endl;
		return -1;
	}
	if (keypoints.size() > 10) {
		std::sort(keypoints.begin(), keypoints.end(), [](const cv::KeyPoint& a, const cv::KeyPoint& b) {
			return a.response > b.response;
		});
		keypoints.resize(10);
	}

	int height = gray_image.rows;
	int width = gray_image.cols;
	cv::Mat markedImage(height, width, CV_8UC1, cv::Scalar(0));
	cv::Point2f minkpt;
	float minval = 255;
	float minrespone = 0;
	for (auto kpt : keypoints) {
		cv::Point2f pt, minpt;

		pt = kpt.pt;

		//int findMinIn3x3Regions(gray_image, int&mVal, cv::Point mLoc);
		int pixval = gray_image.at<uchar>(pt);
		float respone = kpt.response;
		////std::cout << "pixval::" << pixval << "  respone::" << respone << std::endl;
		//int pixval = gray_image.at<uchar>(pt);
		if (pixval < minval) {
			minkpt = pt;
			minval = pixval;
			minrespone = respone;
		}

	}
	////std::cout << "minval::" << minval << "  minrespone::" << minrespone << std::endl;
	int lastrespone;
	if (minrespone > 100) {
		lastrespone = minrespone * 0.7;
	}
	else {
		lastrespone = minrespone * 1.0;
	}

	////std::cout << "lastrespone::" << lastrespone << std::endl;

	markConnectedPoints(gray_image, markedImage, minkpt, lastrespone);

	//cv::imwrite("trackmarkedImage.jpg",markedImage);

	std::vector<std::vector<cv::Point>> contours;
	cv::Mat binImg;

	cv::findContours(markedImage, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	////std::cout<<"contours::"<<contours.size()<<std::endl;
	//cv::imshow("markedImage", markedImage);
	//cv::waitKey(10);
	if (contours.empty()) {
		//如果还没有扩大搜索范围
		//cv::imshow("contoursem", gray_image);
		//cv::waitKey(0);
		//std::cout << "...contours -1...." << std::endl;
		return -1;
	}
	else {
		if (contours.size() == 1) {
			cv::Rect rect = cv::boundingRect(contours[0]);
			if (rect.width *rect.height < 2)return -1;
			outRect = rect;
			return 0;
		}
		else
		{
			int cx = width / 2;
			int cy = height / 2;
			int mindist = width * height;
			float prearea = (_roi.width*_roi.height) *1.5;
			cv::Rect centRect;
			for (auto cont : contours) {
				cv::Rect rect = cv::boundingRect(cont);
				if (rect.width *rect.height < 3) continue;
				float valarea = cv::contourArea(cont);
				int bcx = rect.x + rect.width / 2;
				int bcy = rect.y + rect.height / 2;

				int dist = std::abs(valarea - prearea);
				if (dist < mindist && valarea < prearea  && valarea>2) {
					mindist = dist;
					centRect = rect;

				}
			}
			if (centRect.empty()) {
				// 使用小的respone再搜索一次
				lastrespone = lastrespone = minrespone * 0.5;
				markConnectedPoints(gray_image, markedImage, minkpt, lastrespone);
				//cv::imshow("markedImage2", markedImage);
				//cv::waitKey(10);
				//cv::findContours(markedImage, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
				if (contours.empty()) {
					//std::cout << "...contours2  -1...." << std::endl;
					return -1;
				}
				else
				{
					for (auto cont : contours) {
						cv::Rect rect = cv::boundingRect(cont);
						if (rect.width *rect.height < 3) continue;
						float valarea = cv::contourArea(cont);
						int bcx = rect.x + rect.width / 2;
						int bcy = rect.y + rect.height / 2;

						int dist = std::abs(valarea - prearea);
						if (dist < mindist && valarea < prearea  && valarea>2) {
							mindist = dist;
							centRect = rect;
						}
					}

					if (centRect.empty()) {
						//std::cout << "...centRect  -1...." << std::endl;
						return-1;
					}
				}
			}
			outRect = centRect;
		}
	}
	return 0;
}

// Initialize tracker 
int KCFTracker::init(const cv::Rect &roi, cv::Mat& image)
{
	////std::cout<<"...............init................"<<std::endl;

	imCX = int(image.cols / 2.0);
	imCY = int(image.rows / 2.0);

	_initCompleted = false;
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

	}


	////std::cout << "_roi::" << _roi << std::endl;

	cv::Mat	cutim;
	cv::Rect extracted_roi, extect;
	Res = getFeatures(image, _tmpl, cutim, extracted_roi, 1);//只有第一次初始化的时候，第二个形参才为1，对第一帧特征进行汉宁窗平滑
	if (Res == -1) {
		return -1;
	}
	_prob = createGaussianPeak(size_patch[0], size_patch[1]);//创建高斯峰，只有第一帧才用到
	_alphaf = cv::Mat(size_patch[0], size_patch[1], CV_32FC2, float(0));////alphaf初始化
	train(_tmpl, 1.0); // train with initial frame

	// update

	_initObImg = cutim.clone();
	cutim.release();
	extect.x = _roi.x - extracted_roi.x;
	extect.y = _roi.y - extracted_roi.y;
	extect.width = _roi.width;
	extect.height = _roi.height;
	_initRect = extect;
	_initcutRect = extracted_roi;


	_initCompleted = true;
	return 0;
}

int KCFTracker::roiDetectfst(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi) {
	int Res = -1;

	cv::Rect newroi;
	cv::Mat im = image.clone();
	////std::cout << "roi::" << roi << std::endl;
	Res = RectTools::paddRoi(image, roi, newroi, 1);
	if (Res == -1) {
		//std::cout << "....paddRoi -1...." << std::endl;
		return -1;
	}

	// 在求出当前点击的中心点 在新坐标抠图的相对位置
	cv::Point new_rc;
	new_rc.x = roi.x + roi.width / 2.0 - newroi.x;
	new_rc.y = roi.y + roi.height / 2.0 - newroi.y;
	////std::cout << "new_rc::" << new_rc << std::endl;

	// 梯度求导得到疑似目标的位置
	auto t0 = std::chrono::high_resolution_clock::now();
	cv::Rect boundingRect, fastOutRect;
	std::vector<cv::Rect> boundingRects;
	cv::Mat cimg, roiimg;
	cimg = image.clone();
	try
	{
		roiimg = cimg(newroi);
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return -1;
	}


	int sca = 1;
	if (mulitcore) {
		cv::Mat reimg, tpimg;
		TopHat(roiimg, tpimg);

		Res = singlefastFindRect(tpimg, fastOutRect, 1);
		if (Res == -1) {
			////std::cout << ".........big sca 4........" << std::endl;
			sca = 4;
			int height = roiimg.rows / sca;
			int width = roiimg.cols / sca;
			cv::resize(roiimg, reimg, cv::Size(width, height));
			Res = singlefastFindRect(tpimg, fastOutRect, 1);
			fastOutRect.x *= sca;
			fastOutRect.y *= sca;
			fastOutRect.width *= sca;
			fastOutRect.height *= sca;
		}


		if (Res == -1) {

			Res = singlefastFindRect(tpimg, fastOutRect, 0);
		}
		if (Res == -1) {
			////std::cout << ".........small sca 4........" << std::endl;
			sca = 4;
			int height = roiimg.rows / sca;
			int width = roiimg.cols / sca;
			Res = singlefastFindRect(tpimg, fastOutRect, 0);
			fastOutRect.x *= sca;
			fastOutRect.y *= sca;
			fastOutRect.width *= sca;
			fastOutRect.height *= sca;
		}
	}
	else {
		//Res = fastFindRect(roiimg, fastOutRect);
		Res = rectroidetect(roiimg, newroi, fastOutRect);
		if (Res == -1) {
			return -1;
		}
	}
	fastOutRect.x *= sca;
	fastOutRect.y *= sca;
	fastOutRect.width *= sca;
	fastOutRect.height *= sca;

	////std::cout<<"fastOutRect::"<<fastOutRect<<std::endl;
	if (Res == -1) {
		//std::cout << "...fastFindRect -1...." << std::endl;
		return -1;
	}
	else
	{
		// 映射回原图
		outroi.x = fastOutRect.x + newroi.x ;
		outroi.y = fastOutRect.y + newroi.y;
		outroi.width = fastOutRect.width;
		outroi.height = fastOutRect.height;

		return 0;
	}

}

int KCFTracker::roiDetect(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi) {
	int Res = -1;
	cv::Rect newroi;
	cv::Mat im = image.clone();

	Res = RectTools::paddRoi(image, roi, newroi, 2);
	if (Res == -1) {
		//std::cout << "....paddRoi -1...." << std::endl;
		return -1;
	}

	// 一种是fast点  一种是梯度

	// 在求出当前点击的中心点 在新坐标抠图的相对位置
	cv::Point new_rc;
	new_rc.x = roi.x + roi.width / 2.0 - newroi.x;
	new_rc.y = roi.y + roi.height / 2.0 - newroi.y;
	////std::cout << "new_rc::" << new_rc << std::endl;
	////std::cout << "newroi::" << newroi << std::endl;
	// 梯度求导得到疑似目标的位置
	//auto t0 = std::chrono::high_resolution_clock::now();
	cv::Rect boundingRect;
	std::vector<cv::Rect> boundingRects;
	cv::Mat cimg = image.clone();
	cv::Mat scharrx, scharry, edge_Scharr, MORPH_CLOSE;
	cv::Mat roiimg = cimg(newroi);

	// 以fast找到
	cv::Mat maskimg;
	cv::Scalar meanValue = cv::mean(roiimg);
	cv::threshold(roiimg, maskimg, meanValue[0], 1, cv::THRESH_BINARY_INV);
	std::thread threadX(computeSobelX, std::ref(roiimg), std::ref(scharrx));
	std::thread threadY(computeSobelY, std::ref(roiimg), std::ref(scharry));
	threadX.join();
	threadY.join();
	edge_Scharr = scharrx + scharry;

	cv::threshold(edge_Scharr, MORPH_CLOSE, 200, 255, cv::THRESH_BINARY);
	cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	cv::dilate(MORPH_CLOSE, MORPH_CLOSE, kernel1);

	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	cv::findContours(MORPH_CLOSE, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	if (contours.empty()) {
		return -1;
	}

	if (!contours.empty()) {

		for (const auto& cont : contours) {
			double area = cv::contourArea(cont);
			if (area > contourAreaThead) {
				boundingRect = cv::boundingRect(cont);
				boundingRects.push_back(boundingRect);
				////std::cout << "boundingRect::" << boundingRect << std::endl;
				//cv::rectangle(roiimg, boundingRect, cv::Scalar(255, 0, 0), 1);

			}
		}
	}
	else {

		return -1;

	}

	if (boundingRects.empty()) {
		return -1;
	}
	int bmindistance = 10000;
	cv::Rect bestbr;
	for (auto br : boundingRects) {
		float bcx = br.x + br.width / 2;
		float bcy = br.y + br.height / 2;
		////std::cout << "bcx::" << bcx << ";" << "bcy::" << bcy << std::endl;
		float bdistance = std::abs(bcx - new_rc.x) + std::abs(bcy - new_rc.y);
		if (bdistance < bmindistance) {
			bmindistance = bdistance;
			bestbr = br;
		}
	}
	// 映射回原图
	outroi.x = bestbr.x + newroi.x;
	outroi.y = bestbr.y + newroi.y;
	outroi.width = bestbr.width;
	outroi.height = bestbr.height;




	return 0;
}




// Update position based on the new frame
int KCFTracker::update(cv::Mat& image, cv::Rect& outRect)
{
	////std::cout << "...............updata............."<<std::endl;
	if (_roi.x + _roi.width <= 0) _roi.x = -_roi.width + 1;
	if (_roi.y + _roi.height <= 0) _roi.y = -_roi.height + 1;
	if (_roi.x >= image.cols - 1) _roi.x = image.cols - 2;
	if (_roi.y >= image.rows - 1) _roi.y = image.rows - 2;

	int brx = _roi.x + _roi.width;
	int bry = _roi.y + _roi.height;
	if (_roi.width < 1 || _roi.height < 1 || brx<1 || bry<1 || _roi.x>image.cols || _roi.y>image.rows) {
		return -1;
	}

	float cx = _roi.x + _roi.width / 2.0f;//中心点
	float cy = _roi.y + _roi.height / 2.0f;


	float peak_value;
	double psrv;
	cv::Mat featImg, cutim, cutimBin;
	cv::Rect extracted_roi;
	int Res = getFeatures(image, featImg, cutim, extracted_roi, 0, 1.0f);
	if (Res == -1) {
		return -1;
	}

	// .............................判断时否是火 高亮 255  
	// 判断时否是火 高亮 255  
	std::vector<std::vector<cv::Point>> contoursCut;
	cv::threshold(cutim, cutimBin, 245, 1, cv::THRESH_BINARY);
	cv::Scalar pixSum = cv::sum(cutimBin);
	float blackPixNum = pixSum[0];
	if (blackPixNum > FireTheshold) {
		haveFire = true;
	}
	else
	{
		haveFire = false;
	}
	// .............................判断时否是火

	// ............ 有火直接进入检测 不追踪 .............//
	if (!haveFire) {
		cv::Point2f res = detect(_tmpl, featImg, peak_value, psrv);//获取response的位置
		scale_step = 1;
		//处理尺度变化的情况
		if (scale_step != 1) {
			// Test at a smaller _scale
			float new_peak_value;

			Res = getFeatures(image, featImg, cutim, extracted_roi, 0, 1.0f);
			if (Res == -1) {
				return -1;
			}
			cv::Point2f new_res = detect(_tmpl, featImg, new_peak_value, psrv);
			//update roi and other parameter 更新roi区域及其参数
			if (scale_weight * new_peak_value > peak_value) {
				res = new_res;
				peak_value = new_peak_value;
				_scale /= scale_step;
				_roi.width /= scale_step;
				_roi.height /= scale_step;
			}

			// Test at a bigger _scale
			Res = getFeatures(image, featImg, cutim, extracted_roi, 0, 1.0f);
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


		// Adjust by cell size and _scale ????????????cell size????????????????????
		_roi.x = cx - _roi.width / 2.0f + int((float)res.x * cell_size * _scale);
		_roi.y = cy - _roi.height / 2.0f + int((float)res.y * cell_size * _scale);
		//超出边界的情况
		if (_roi.x >= image.cols - 1) _roi.x = image.cols - 1;
		if (_roi.y >= image.rows - 1) _roi.y = image.rows - 1;
		if (_roi.x + _roi.width <= 0) _roi.x = -_roi.width + 2;
		if (_roi.y + _roi.height <= 0) _roi.y = -_roi.height + 2;

		//assert(_roi.width >= 0 && _roi.height >= 0);
		if (_roi.width < 0 || _roi.height < 0) {
			//std::cout << "..._roi.width < 0 || _roi.height < 0 -1...." << std::endl;
			return -1;
		}



		//上面得到roi新的位置之后，再重新训练得到相关滤波器
		cv::Mat x;
		Res = getFeatures(image, x, cutim, extracted_roi, 0);
		train(x, interp_factor);//训练得到新的滤波器
		
	}

	if (ReDetect) {
		if (PSR < 5 || PKVAL < 0.5 || haveFire) {

			cv::Rect fastOutRect, preRoi;
			preRoi = _roi;

			cv::Rect newroi;
			newroi.x = preRoi.x - 100;
			newroi.y = preRoi.y - 100;
			newroi.width = preRoi.width + 200;
			newroi.height = preRoi.height + 200;

			int Res = roiDetectfst(image, newroi, fastOutRect);
			if (Res == -1) {
				//std::cout << "...roiDetectfst -1...." << std::endl;
				return -1;
			}
			else {
				// 中心点+原来的宽高
				int cx = fastOutRect.x + fastOutRect.width / 2;
				int cy = fastOutRect.y + fastOutRect.height / 2;
				outRect.x = cx - _roi.width / 2;
				outRect.y = cy - _roi.height / 2;
				outRect.width = _roi.width;
				outRect.height = _roi.height;
				_roi = outRect;
				/*
				if (openDtUpdate) {
					cv::Mat x;
					Res = getFeatures(image, x, cutim, extracted_roi, 0);//提取新的roi特征
					train(x, interp_factor);//训练得到新的滤波器
				}*/
				return 0;
			}
		}
	}
	





	// 
	outRect = _roi;



	return 0;
}

int KCFTracker::getFeatures2(const cv::Mat& image, cv::Mat& outing, float scale_adjust, cv::Rect rroi, cv::Size ttmpl_sz, float sscale)
{
	cv::Rect extracted_roi;

	float cx = rroi.x + rroi.width / 2;
	float cy = rroi.y + rroi.height / 2;


	extracted_roi.width = scale_adjust * sscale * ttmpl_sz.width;
	extracted_roi.height = scale_adjust * sscale * ttmpl_sz.height;

	////std::cout << "extracted_roi::" << extracted_roi << std::endl;
	// center roi with new size
	extracted_roi.x = cx - extracted_roi.width / 2;
	extracted_roi.y = cy - extracted_roi.height / 2;
	cv::Mat FeaturesMap, z;

	cv::Mat img = image.clone();
	int Res = RectTools::subwindow(image, z, extracted_roi, cv::BORDER_REPLICATE);
	if (Res == -1) {
		return -1;
	}
	if (z.cols != ttmpl_sz.width || z.rows != ttmpl_sz.height) {
		cv::resize(z, z, ttmpl_sz);
	}

	FeaturesMap = RectTools::getGrayImage(z);
	FeaturesMap -= (float) 0.5; // In Paper;
	size_patch[0] = z.rows;
	size_patch[1] = z.cols;
	size_patch[2] = 1;
	FeaturesMap = hann.mul(FeaturesMap);//特征与汉宁窗相乘，起平滑作用
	outing = FeaturesMap;
	return 0; //最后返回的是与汉宁窗相乘后的结果，，，后续还要进行与相关滤波器作相关
}
void KCFTracker::executeDetect(cv::Mat z, cv::Mat image, float scale_adjust, cv::Rect rroi, cv::Size ttmpl_sz, float sscale, detectData& dd) {
	float peak_value;
	double psrv;

	//cv::Mat p = getFeatures(image, 0, scale_adjust);
	cv::Mat p;
	int Res = getFeatures2(image, p, scale_adjust, rroi, ttmpl_sz, sscale);
	cv::Point2f res = detect(z, p, peak_value, psrv);//获取response的位置
	dd.res = res;
	dd.scale = scale_adjust;
	dd.peak_value = peak_value;
	dd.psr = psrv;
}
//
int KCFTracker::updateThread(cv::Mat& image, cv::Rect& outRect) {
	// 判断坐标是否不正常
		// 如果尺寸小于0直接退出
	if (_roi.width <= 0 || _roi.height <= 0) return -1;
	float cx = _roi.x + _roi.width / 2.0f;//中心点
	float cy = _roi.y + _roi.height / 2.0f;

	detectData dd1, dd2, dd3;
	float scale1 = 1;
	float scale2 = 0.95;
	float scale3 = 1.05;
	//executeDetect(_tmpl, image, scale1, _roi, _tmpl_sz, _scale, dd1);
	// executeDetect(cv::Mat z, cv::Mat image, float scale_adjust, detectData& dd, cv::Rect rroi, cv::Size ttmpl_sz, float sscale)
	auto t0 = std::chrono::high_resolution_clock::now();
	std::thread thr1(&KCFTracker::executeDetect, this, _tmpl, (image), (scale1), (_roi), (_tmpl_sz), (_scale), std::ref(dd1));
	std::thread thr2(&KCFTracker::executeDetect, this, (_tmpl), (image), (scale2), (_roi), (_tmpl_sz), (_scale), std::ref(dd2));
	std::thread thr3(&KCFTracker::executeDetect, this, (_tmpl), (image), (scale3), (_roi), (_tmpl_sz), (_scale), std::ref(dd3));

	thr1.join();
	thr2.join();
	thr3.join();
	auto t1 = std::chrono::high_resolution_clock::now();
	auto usetime = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0);
	////std::cout << "thread use time::" << usetime.count() << "ms" << std::endl;
	// 对所有的dd进行比对
	cv::Point2f newres;
	float newscale = 1;
	float newpeak_value = 0;
	double newpsr = 0;
	std::vector<detectData> ddAll;
	ddAll.push_back(dd1);
	ddAll.push_back(dd2);
	ddAll.push_back(dd3);
	for (auto dd : ddAll) {
		if (dd.peak_value > newpeak_value) {
			newpeak_value = dd.peak_value;
			newscale = dd.scale;
			newres = dd.res;
			newpsr = dd.psr;
		}
	}
	_scale *= newscale;
	_roi.width *= newscale;
	_roi.height *= newscale;
	PSR = newpsr;
	_roi.x = cx - _roi.width / 2.0f + ((float)newres.x * cell_size * _scale);
	_roi.y = cy - _roi.height / 2.0f + ((float)newres.y * cell_size * _scale);
	//超出边界的情况
	if (_roi.x >= image.cols) _roi.x = image.cols;
	if (_roi.y >= image.rows) _roi.y = image.rows;
	if (_roi.x < 0) _roi.x = 0;
	if (_roi.y < 0) _roi.y = 0;

	if (_roi.width < 0 || _roi.height < 0) {
		std::wcout << "..._roi.width < 0 || _roi.height < 0..." << std::endl;
		return -1;
	}
	//上面得到roi新的位置之后，再重新训练得到相关滤波器
	cv::Mat cutim, x;
	cv::Rect exrect;
	int Res = getFeatures(image, x, cutim, exrect, 0);//提取新的roi特征
	train(x, interp_factor);//训练得到新的滤波器
	outRect = _roi;

	////std::cout << "_roi::" << _roi << std::endl;
	return 0;
}


// Detect object in the current frame.
cv::Point2f KCFTracker::detect(cv::Mat& z, cv::Mat& x, float &peak_value, double& psr)
{
	using namespace FFTTools;



	cv::Mat k = gaussianCorrelation(x, z);//作相关运算
	cv::Mat res = (real(fftd(complexMultiplication(_alphaf, fftd(k)), true)));//获得response
	//cv::imshow("res", res);
	//psr = calResponeVal(res);
	psr = calPSR(res);
	PSR = psr;
	//minMaxLoc only accepts doubles for the peak, and integer points for the coordinates
	cv::Point2i pi;//存放响应response最大值所在的位置
	double pv;//pv存放响应response最大值
	//找到输入数组的最大/最小值，此处寻找最大值，pv存放最大值，pi存放最大值所在的位置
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

	return p; //responses最大响应对应的目标位置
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
int KCFTracker::getFeatures(const cv::Mat& image, cv::Mat& outimg, cv::Mat& cutim, cv::Rect&extracted_roi, bool inithann, float scale_adjust)
{


	float cx = _roi.x + _roi.width / 2;
	float cy = _roi.y + _roi.height / 2;

	if (inithann) {//汉宁窗??????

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
			// original code from paper:
			/*if (sqrt(padded_w * padded_h) >= 100) {   //Normal size
				_tmpl_sz.width = padded_w;
				_tmpl_sz.height = padded_h;
				_scale = 1;
			}
			else {   //ROI is too big, track at half size
				_tmpl_sz.width = padded_w / 2;
				_tmpl_sz.height = padded_h / 2;
				_scale = 2;
			}*/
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
	extracted_roi.x = cx - extracted_roi.width / 2;
	extracted_roi.y = cy - extracted_roi.height / 2;
	int btx = extracted_roi.x + extracted_roi.width;
	int bty = extracted_roi.y + extracted_roi.height;


	cv::Mat FeaturesMap;
	// 在本帧中获取前一帧目标位置的子窗口
	cv::Mat z,cpimg;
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

	cutim = z.clone();
	//然后要对z提取特征，然后再到频域上与相关滤波器作相关，得到response之后产生新的目标位置

	if (z.cols != _tmpl_sz.width || z.rows != _tmpl_sz.height) {
		cv::resize(z, z, _tmpl_sz);
	}

	

	FeaturesMap = RectTools::getGrayImage(z);
	FeaturesMap -= (float) 0.5; // In Paper;
	size_patch[0] = z.rows;
	size_patch[1] = z.cols;
	size_patch[2] = 1;


	if (inithann) {//只有在第一帧的时候才会用到，创建/初始化 汉宁窗
		createHanningMats();
	}
	FeaturesMap = hann.mul(FeaturesMap);//特征与汉宁窗相乘，起平滑作用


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

	// 自适应计算spr值
	if (countFrames < countFramesThreshold) {
		countFramesPsrVal += newpsr;
		countFrames += 1;
	}
	if (countFrames == countFramesThreshold) {
		UpdateThreshold = (countFramesPsrVal / countFrames)* PsrValRatio;
		////std::cout<<"UpdateThreshold::"<< UpdateThreshold <<std::endl;
		countFrames += 1;
	}
}

double KCFTracker::calPSR(cv::Mat& response) {
	// 1. 定位峰值
	cv::Point maxLoc;
	double maxVal;
	cv::minMaxLoc(response, nullptr, &maxVal, nullptr, &maxLoc);
	////std::cout << "calPSr maxpone::" << maxVal << std::endl;
	// 2. 设置峰值区域 (7x7)
	const int margin = 5;
	int top = std::max(0, maxLoc.y - margin);
	int bottom = std::min(response.rows, maxLoc.y + margin + 1);
	int left = std::max(0, maxLoc.x - margin);
	int right = std::min(response.cols, maxLoc.x + margin + 1);

	// 3. 计算旁瓣统计
	double sum = 0.0, sqSum = 0.0;
	int count = 0;

	for (int y = 0; y < response.rows; ++y) {
		for (int x = 0; x < response.cols; ++x) {
			// 跳过峰值区域
			if (y >= top && y < bottom && x >= left && x < right)
				continue;

			float val = response.at<float>(y, x);
			sum += val;
			sqSum += val * val;
			count++;
		}
	}

	// 4. 计算均值和标准差
	const double mean = sum / count;
	const double variance = (sqSum / count) - (mean * mean);
	const double stddev = std::sqrt(std::max(variance, 0.0));

	// 5. 计算PSR
	const double epsilon = 1e-6;
	return (maxVal - mean) / (stddev + epsilon);
}

double KCFTracker::calResponeVal(cv::Mat& respone) {
	// 先放大 在计算psr值

	cv::Mat outimg;
	std::vector<std::vector<cv::Point>> outContours;
	double minVal, maxVal;
	cv::Point2i piMax, piMin;

	cv::minMaxLoc(respone, &minVal, &maxVal, &piMin, &piMax);

	int topLeftX, topLeftY, bottomRightX, bottomRightY;
	topLeftX = piMax.x - 5;
	topLeftY = piMax.y - 5;
	bottomRightX = piMax.x + 5;
	bottomRightY = piMax.y + 5;

	if (topLeftX < 0)topLeftX = 0;
	if (topLeftY < 0)topLeftY = 0;
	if (bottomRightX > respone.rows)bottomRightX = respone.rows;
	if (bottomRightY > respone.cols)bottomRightY = respone.cols;

	float responeNoZeroSum = 0, responeMean = 0, responeVariance = 0, responeStddev;
	float preventZero = 0.00005;
	int responeValNum = 0;
	for (int i = 0; i < respone.rows; ++i) {
		for (int j = 0; j < respone.cols; ++j) {
		
			if (i >= topLeftX && i <= bottomRightX && j >= topLeftY && j <= bottomRightY) {
				continue;
			}
		
			else {
				float val = respone.at<float>(i, j);
				responeValNum += 1;
				responeNoZeroSum += val;
			}
		}
	}

	responeMean = responeNoZeroSum / (responeValNum + preventZero);
	float squareSum = 0, apceSum = 0;
	for (int i = 0; i < respone.rows; ++i) {
		for (int j = 0; j < respone.cols; ++j) {

			float val2 = respone.at<float>(i, j);
			apceSum += (val2 - minVal);

			if (i > topLeftX && i < bottomRightX && j>topLeftY && j < bottomRightY) {
				continue;
			}
		
			else {
				squareSum += (val2 - responeMean) * (val2 - responeMean);
			}
		}
	}

	responeVariance = squareSum / (responeValNum + preventZero);
	responeStddev = std::sqrt(responeVariance);

	float psr;
	     
	psr = (maxVal - responeMean) / (responeStddev + preventZero);
	//std::cout << "...............................................psr::" << psr << std::endl;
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
		//std::cout << "...fail init, please again....." << std::endl;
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


	if (PSR < 20) {
		return -1;
	}



	resultOUT->rec = resroi;

	return 0;
}

int KCFTracker::Algorithm_DoProcess_mode(FrameInfo* frame, AlgorObjectArray *resultIN, AlgorObjectArray *resultOUT, int flag) {
	// 自动模式
	// 第一次初始化 创建一个flag标记 等完成后状态改变 进去update阶段 追踪完成后需要状态发生改变 如何判断状态结束 
	// 外界随时会打断程序，如果判断需要重新初始化，初始化的权限给出去 但需要知道初始化的状态
	// 模式1 给一个flag 、roi 指导初始化
	// 模式2 给一张img进行追踪

	cv::Mat image;
	cv::Rect inRect, outroi;
	int Res = -1;
	// 1. 取图 框
	image = frame->img;
	int w = image.cols;
	int h = image.rows;
	// 2.flag 0 初始化
	isAttacking  = resultIN->isLaserAttack;
	////std::cout<<"isAttacking::::"<<isAttacking<<std::endl;
	if (flag == 0) {
		inRect = resultIN->rec;

		if (inRect.width > w || inRect.height > h) {
			//std::cout << "..._roi is too big....." << std::endl;
			//std::cout << "...fail init, please again....." << std::endl;

			return -1;
		}

		inRect = cv::Rect(370,50,750,400);
		Res = init(inRect, image);
		if (Res == -1) {
			//std::cout << "...fail init, please again....." << std::endl;
			return -1;
		}
		else {
			InitT = true;
			return 0;
		}


	}
	else if (flag == 1)
	{
		// 进入追踪状态  initTrue判断init是否正常
		// //std::cout<<".....................tacking..........................."<<std::endl;

		// imgnum+=1;
		// std::string path = "jgsaveimg/"+std::to_string(imgnum)+".jpg";
		// cv::imwrite(path,image);





		if (InitT) {

			// 防止极大值
			if (_roi.width > w || _roi.height > h) {
				//std::cout << "..._roi is too big....." << std::endl;
				//std::cout << "...fail init, please again....." << std::endl;
				InitT = false;// 
				return -1;
			}
			int fterror = -1;
			cv::Rect resroi;
			Res = update(image, resroi);

			int disRect = INT8_MAX;

			if (Res == -1) {
				lossnum += 1;
				//std::cout << "loss num::" << lossnum << std::endl;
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
			//std::cout << ".....please init first......" << std::endl;
			return -1;
		}
	}
	else if (flag == 2) {

		
		return 0;
	}
	else if (flag == 3) {
		// 单追踪
		cv::Rect resroi;
		Res = update(image, resroi);
		resultOUT->rec = resroi;

		return 0;
	}
	else
	{
		return -1;
	}

}