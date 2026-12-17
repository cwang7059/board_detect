#include <iostream>
#include <opencv2/opencv.hpp>
#include<thread>
#include<time.h>
#include"track.h"
#include"detectTrack.h"
#include"threadPooling.h"
#include"mycommon.h"
#include"recttools.hpp"

DETECTTRACK::DETECTTRACK()
	: 
	centTrack_(std::make_unique<CentroidTracking>(30,300)),
	pool_(std::make_unique <ThreadPool>(2)),
	kcfTrack_(std::make_unique <KCFTracker>(false, false, true, false)),
	detector_(std::make_unique <CloudObjectDetector>(Cerror))
{
	// ʹ�ó�Ա������ʼ��
	fast_big = cv::FastFeatureDetector::create(20, true, cv::FastFeatureDetector::TYPE_9_16);

}


void DETECTTRACK::fast_point(cv::Mat gray) {
	// Implementation of fast_point function

}

double DETECTTRACK::calculateMean(cv::Mat image) {
	int width = image.rows;
	int height = image.cols;
	int total = width * height;
	double sum = 0.0;
	int pnum = 0;
	for (int i = 0; i < image.rows; i++) {
		for (int j = 0; j < image.cols; j++) {
			int pval = image.at<uchar>(i, j);
			if (pval < calHighThreadPixThresh) {
				sum += pval;
				pnum += 1;
			}

		}
	}
	return int(sum / pnum);
}
double DETECTTRACK::calculateMean_small(cv::Mat image) {
	int width = image.rows;
	int height = image.cols;
	int total = width * height;
	double sum = 0.0;
	int pnum = 0;
	for (int i = 0; i < image.rows; i++) {
		for (int j = 0; j < image.cols; j++) {
			int pval = image.at<uchar>(i, j);
			if (pval > calLowThreadPixThresh  ) {
				sum += pval;
				pnum += 1;
			}

		}
	}
	return int(sum / pnum);
}

// ���ڼ���һ��ͼ�������Ӧ��ֵ  ��ϴ�����ֵ  ƽ���˸���
int DETECTTRACK::calImageThread(cv::Mat& img, int DownSamplingRatio) {
	int cols = img.cols / DownSamplingRatio; //��
	int rows = img.rows / DownSamplingRatio; // ��

	cv::Mat imgR;
	cv::resize(img, imgR, cv::Size(cols, rows));

	int thrLowS = calculateMean_small(imgR);
	int thrLowO = myOtsu(imgR);
	int thrLast = int((thrLowS + thrLowO) / 2);
	////std::cout << "thrLowS::" << thrLowS << " thrLowO::" << thrLowO << "thrLast::" << thrLast << std::endl;
	return thrLast;
}

double DETECTTRACK::fast_get_thresh(cv::Mat gray) {
	// Implementation of fast_get_thresh function


	// ��¼������ʼִ�е�ʱ��
	double t0 = static_cast<double>(cv::getTickCount());

	// ��ͼ���С��Сһ��
	cv::Mat resizedGray;
	cv::resize(gray, resizedGray, cv::Size(gray.cols / 2, gray.rows / 2));

	if (!fast_big) {
		// ��� fast_big Ϊ�գ����ܷ����˳�ʼ������
		std::cerr << "Error: fast_big is not initialized." << std::endl;
		return 0.0;
	}

	// ʹ�� fast_big ���������
	std::vector<cv::KeyPoint> keypoints;
	fast_big->detect(resizedGray, keypoints);

	// ������������Ӧֵ����λ��  Ϊʲôȡ��λ����������Сֵ��
	std::vector<float> responses;
	for (const auto& keypoint : keypoints) {
		responses.push_back(keypoint.response);
	}

	// ������ֵ
	double medval = 0.0;
	if (!responses.empty()) {
		std::nth_element(responses.begin(), responses.begin() + responses.size() / 2, responses.end());
		medval = responses[responses.size() / 2];
	}

	// �������ִ��ʱ��
	////std::cout << "fast_get_thresh time: " << (static_cast<double>(cv::getTickCount()) - t0) / cv::getTickFrequency() << std::endl;

	return medval;
}

std::vector<cv::KeyPoint> DETECTTRACK::fast_keypoints(cv::Mat gray) {
	// Implementation of fast_keypoints function
	// �ҵ� FAST �ؼ���
	cv::Mat reimg;
	if (FastResize) {
		int w = gray.cols / 2;
		int h = gray.rows / 2;
		cv::resize(gray, reimg, cv::Size(w, h));
	}
	else {
		reimg = gray;
	}

	std::vector<cv::KeyPoint> keypoints;
	fast_big->detect(reimg, keypoints);
	//////std::cout << "keypoints.size():::" << keypoints.size() << std::endl;


	// ����������������� 10��ѡ����Ӧֵ��ߵ�ǰʮ����
	if (keypoints.size() > 1000) {
		// ������Ӧֵ���ǵ���Ӧ��������������������������
		std::sort(keypoints.begin(), keypoints.end(), [](const cv::KeyPoint& a, const cv::KeyPoint& b) {
			return a.response > b.response;
		});

		// ѡ��ǰʮ��������
		keypoints.resize(1000);
	}

	//��ӡ��Ϣ 
	// ��ͼ�ϻ��ƹؼ���
	//cv::Mat img_fast;
	//cv::drawKeypoints(reimg, keypoints, img_fast, cv::Scalar(255, 0, 0));
	//cv::imshow("img_fast", img_fast);
	//cv::waitKey(10);
	return keypoints;

}

std::vector<std::vector<cv::Point>> DETECTTRACK::calculate_contours(std::vector<std::vector<cv::Point>> contours, double thr1, double thr2, cv::Mat image) {
	// Implementation of calculate_contours function
	// ...
	int h = image.rows;
	int w = image.cols;
	double image_area = h * w;
	std::vector<std::vector<cv::Point>> out_contours;
	//��ȡ����
	for (const auto& contour : contours) {
		//����ÿ�����������
		double area = cv::contourArea(contour);
		
		// ��������������ͼ�������thr1 * image_area
		if (area > 1000) {
			// ������ģ����ʾ��ǰ��������
			cv::Rect boundingRect = cv::boundingRect(contour);
			cv::Mat contImg = image(boundingRect);
			cv::Scalar contImgMean = cv::mean(contImg);
			////std::cout << "contImgMean::" << contImgMean[0] << std::endl;
			cv::Mat roi = image(boundingRect);
			//cv::Mat orgroi = oriImg(boundingRect);

			// ����ROI������
			cv::Mat mask = cv::Mat::zeros(boundingRect.size(), CV_8UC1);
			std::vector<std::vector<cv::Point>> contourROI = { contour };
			for (auto &point : contourROI[0]) {
				point -= cv::Point(boundingRect.x, boundingRect.y);
			}
			cv::drawContours(mask, contourROI, 0, cv::Scalar(255), cv::FILLED);
			//cv::imshow("roi", roi);
			// ����ROI�����ڵľ�ֵ
			cv::Scalar meanValue = cv::mean(roi, mask);
			//cv::Scalar meanValueorg = cv::mean(orgroi, mask);
			////std::cout << "meanValue::" << meanValue[0] << std::endl;
			
			cv::Mat mask2 = cv::Mat::zeros(image.size(), CV_8UC1);
			cv::drawContours(mask2, std::vector<std::vector<cv::Point>>{contour}, -1, cv::Scalar(255), cv::FILLED);
			//cv::imshow("mask", mask2);
			//cv::imwrite("mask.jpg", mask);
			//cv::waitKey(10);

			int num = 0;
			int higherPoint = h;
			int higherPointThresh = 0.5*h;
			int th = h - 5;
			// ������������ĶԱȶȺͷ���
			//////std::cout << "contour::" << contour.size() << std::endl;
			for (const auto& point : contour) {
				//////std::cout << "point::" << point << std::endl;
				int x = point.x;
				int y = point.y;
				if (y > th) {
					num += 1;

				}
				if (y < higherPoint) {
					higherPoint = y;
				}
			}
			////std::cout << "num::" << num << std::endl;
			////std::cout << "higherPoint::" << higherPoint << std::endl;
			////std::cout << "higherPointThresh::" << higherPointThresh << std::endl;
			// ���滹���Լ�һ��ȥ���ڲ����ӶȽϴ������
			// if (num > 0 && variance < 600)
			if (num >= 2 && area < 0.3*image_area && meanValue[0] >20) {// && meanValueorg[0]>200
				// ���ǵײ���
				continue;
			}
			else if (meanValue[0] > 25 && area < 0.3*image_area) {
				// ����̫���������С������
				continue;
			}
			else if (num >= 2 && higherPoint > higherPointThresh) {
				// �ӽ��ײ������С ֱ��ȥ��  Ŀ�겻�������ߵ㲻����ͼ������֮1
				continue;
			}
			else if (num >= 2 && area < 0.25*image_area &&  meanValue[0] > 10) {
				// �ӽ��ײ������С ֱ��ȥ��  Ŀ�겻�������ߵ㲻����ͼ������֮1
				continue;
			}
			else if (meanValue[0]<80 && higherPoint > higherPointThresh) {
				// �ӽ��ײ������С ֱ��ȥ��  Ŀ�겻�������ߵ㲻����ͼ������֮1
				continue;
			}
			else {
				out_contours.push_back(contour);
			}
		}
	}
	
	return out_contours;

}
void DETECTTRACK::get_sky_roi(cv::Mat image, std::vector<std::vector<cv::Point>>& out_contours, cv::Mat& edge_Scharr2, cv::Mat& outtbHat, std::vector<cv::KeyPoint>& keypoints) {
	// Implementation of get_sky_roi function
	cv::Mat scharrx, scharry, sobelx, sobely, edges_Canny, edge_Scharr, MORPH_CLOSE_NOT, scharr_canny46, MORPH_CLOSE, outtest;
	cv::Mat tpHat, bkHat, sobelxy, outSobelxy, sobelTopHat, outScharr, tbHat, scharryxy;

	auto t0 = std::chrono::high_resolution_clock::now();

	// ʹ���̳߳�������

	auto future1 = pool_->enqueue(computeScharrX, std::ref(image), std::ref(scharrx));
	auto future2 = pool_->enqueue(computeScharrY, std::ref(image), std::ref(scharry));
	auto future3 = pool_->enqueue(computeSobelX, std::ref(image), std::ref(sobelx));
	auto future4 = pool_->enqueue(computeSobelY, std::ref(image), std::ref(sobely));

	// �ȴ������������
	future1.wait();
	future2.wait();
	future3.wait();
	future4.wait();


	auto t1 = std::chrono::high_resolution_clock::now();
	auto usetime = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0);
	////std::cout << "derivation use time::" << usetime.count() << "ms" << std::endl;

	cv::addWeighted(sobelx, 0.5, sobely, 0.5, 0, sobelxy);
	cv::addWeighted(scharrx, 0.5, scharry, 0.5, 0, scharryxy);
	sobelxy = sobelx + sobely;
	edge_Scharr = scharrx + scharry;
	//cv::imshow("sobelxy", sobelxy);
	cv::Mat allIm;
	//allIm = edge_Scharr;
	cv::addWeighted(sobelxy, 0.5, scharryxy, 0.5, 0, allIm);

	edge_Scharr2 = allIm.clone();

	auto f0 = std::chrono::high_resolution_clock::now();
	keypoints = fast_keypoints(image);

	auto f1 = std::chrono::high_resolution_clock::now();
	auto fasttime = std::chrono::duration_cast<std::chrono::milliseconds>(f1 - f0);
	////std::cout << "fasttime use time::" << fasttime.count() << "ms" << std::endl;

	//cv::imshow("sobelxy", sobelxy);
	//cv::imshow("edge_Scharr", edge_Scharr);
	//Hist(tbHat);
	//cv::imshow("allIm", allIm);

	// �ڼ���������ֵʱ���������Ƿ�һ��

	int lowThread = calImageThread(allIm, 4);//

	cv::threshold(allIm, MORPH_CLOSE, lowThread, 255, cv::THRESH_BINARY);
	if (useRemoveCloud) {
		cv::Mat rcimg;
		int lowThreadim = calImageThread(image, 4);
		int thv = 255 - lowThreadim;
		////std::cout << "lowThreadim::" << lowThreadim << std::endl;
		////std::cout << "thv::" << thv << std::endl;
		cv::threshold(image, rcimg, lowThreadim, 1, cv::THRESH_BINARY_INV);
		outtbHat = rcimg;
		//cv::imshow("rcimg", rcimg * 255);
	}

	//cv::imshow("MORPH_CLOSE", MORPH_CLOSE);
	cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	cv::dilate(MORPH_CLOSE, MORPH_CLOSE, kernel1);
	cv::bitwise_not(MORPH_CLOSE, MORPH_CLOSE_NOT);
	//cv::imshow("MORPH_CLOSE_NOT", MORPH_CLOSE_NOT);

	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	cv::findContours(MORPH_CLOSE_NOT, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	////std::cout << "contours::" << contours.size() << std::endl;
	// ��������
	auto out1 = std::chrono::high_resolution_clock::now();

	out_contours = calculate_contours(contours, 0.01, 0.25, allIm);
	auto out2 = std::chrono::high_resolution_clock::now();
	auto out_contourstime = std::chrono::duration_cast<std::chrono::milliseconds>(out2 - out1);
	////std::cout << "out_contourstime use time::" << out_contourstime.count() << "ms" << std::endl;
}



std::vector<cv::Rect> DETECTTRACK::get_sky_ob(std::vector<std::vector<cv::Point>>& out_contours, cv::Mat& edge_Scharr2,cv::Mat& maskim, std::vector<cv::KeyPoint>& keypoints, int flag) {
	// Implementation of get_sky_ob function
	cv::Mat result, Scharr_img, Scharr_img_close, mask, resmak;
	std::vector<std::vector<cv::Point>> contours3;
	mask = cv::Mat::zeros(edge_Scharr2.size(), CV_8U);
	//std::vector<std::vector<cv::Point>> contours_vec{ out_contours[0] };
	auto topt1 = std::chrono::high_resolution_clock::now();
	cv::drawContours(mask, out_contours, -1, 255, cv::FILLED);
	auto topt2 = std::chrono::high_resolution_clock::now();
	auto drawContoursTime = std::chrono::duration_cast<std::chrono::milliseconds>(topt2 - topt1);
	////std::cout << "drawContoursTime use time::" << drawContoursTime.count() << "ms" << std::endl;
	//cv::imshow("mask", mask);
	//cv::imshow("edge_Scharr2", edge_Scharr2);
	// .......................... get sky roi .............................................
	cv::bitwise_and(edge_Scharr2, edge_Scharr2, result, mask = mask);
	//cv::imshow("result", result);
	cv::multiply(result, maskim, resmak);

	//cv::imshow("resmak", resmak);
	//cv::waitKey(10);
	// 0��scharr  1��tophat
	if (flag == 0) {
		cv::threshold(resmak, Scharr_img, 200, 255, cv::THRESH_BINARY);
		//cv::imshow("Scharr_img", Scharr_img);
		// ......................... get ob..................................................
		cv::Mat kernel2 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
		cv::morphologyEx(Scharr_img, Scharr_img_close, cv::MORPH_CLOSE, kernel2);
		//cv::imshow("Scharr_img_close", Scharr_img_close);
		//cv::waitKey(0);
		//cv::findContours(Scharr_img_close, contours3, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		cv::findContours(Scharr_img_close, contours3, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		////std::cout << "contours3.size() ::"<< contours3.size() << std::endl;
		////std::cout << "keypoints::" << keypoints.size() << std::endl;
		std::vector<cv::Rect> trackes;
		if (!contours3.empty()) {
			for (const auto& cont : contours3) {
				double area = cv::contourArea(cont);
				double MaxThread = edge_Scharr2.rows * edge_Scharr2.cols *obAreaThreshM;
				// ��Ŀ���������С����������  �Գ�����Ҳ��������
				////std::cout << "area::" << area << std::endl;
				// Բ�ζ�
				double perimeter = cv::arcLength(cont, true);
				double circularity = 4 * CV_PI * (area / (perimeter * perimeter));
				////std::cout << "circularity::" << circularity << std::endl;
				if (area > obAreaThreshS && circularity> circularityThresh) { // && area<500
					double evalcont = evaluateShape(cont);
					cv::Rect boundingRect = cv::boundingRect(cont);

					int bcx = boundingRect.x + boundingRect.width / 2;
					int bcy = boundingRect.y + boundingRect.height / 2;
					////std::cout << "boundingRect::" << boundingRect << std::endl;
					////std::cout << "evalcont::" << evalcont << std::endl;
				
					auto s_time = std::chrono::high_resolution_clock::now();

					for (auto kypt : keypoints) {
						
						cv::Point2f pt = kypt.pt ;
						if (FastResize) {
							pt.x = pt.x * 2;
							pt.y = pt.y * 2;
						}
						
						float dist = std::abs(bcx - pt.x) + std::abs(bcy - pt.y);
						//float distThresh = boundingRect.width + boundingRect.width + 5;
						double result = cv::pointPolygonTest(cont, pt, false);

						if (result >= 0 ) {//|| dist< distThresh
							////std::cout << "pt::" << pt << std::endl;
							////std::cout << "result::" << result << std::endl;
							//cv::Rect boundingRect = cv::boundingRect(cont);
							// ����Ŀ��ĳ�����
							double whRatio = boundingRect.width / boundingRect.height;
							//////std::cout << "boundingRect::" << boundingRect.width <<"  ;" << boundingRect.height <<std::endl;
							if (whRatio > whRatioThreshS && whRatio < whRatioThreshM) {
								//////std::cout << "whRatio::" << whRatio << std::endl;
								trackes.push_back(boundingRect);
								break;
							}
						}


					}

					auto e_time = std::chrono::high_resolution_clock::now();
					//auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(e_time - s_time);
					auto duration = std::chrono::duration_cast<std::chrono::microseconds>(e_time - s_time);
					////std::cout << "fast pt use tine:::::" << duration.count() << " ΢��" << std::endl;
				}
			}
		}
		return trackes;
	}
	else {
		//cv::Mat kernel2 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
		//cv::morphologyEx(result, result, cv::MORPH_CLOSE, kernel2);
		//cv::imshow("result", result);
		//cv::waitKey(0);
		cv::findContours(result, contours3, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		std::vector<cv::Rect> trackes;
		if (!contours3.empty()) {
			for (const auto& cont : contours3) {
				double area = cv::contourArea(cont);
				if (area > 2) {
					cv::Rect boundingRect = cv::boundingRect(cont);
					//cv::rectangle(image0, boundingRect, cv::Scalar(255, 0, 0), 1);
					trackes.push_back(boundingRect);
				}
			}
		}
		return trackes;
	}



}


  int DETECTTRACK::DetectRoiImg(cv::Mat& image, cv::Rect& roi, cv::Rect& outRoi) {
	  // ����һ��ͼ�� ����ߵ�
	  // ����ѡ�������һ���п�����Ŀ��roi
	  // �ж��ǵ㻹�ǿ�
	  cv::Rect trackRoi, padroi, outR;
	  int cx, cy;
	  if (roi.width == 0 || roi.height == 0) {
		  //��һ����
		  cx = roi.x;
		  cy = roi.y;
		  //��Ϊ�趨һ��������Χ �ݶ�300
		  roi.width = 300;
		  roi.height = 300;
		  trackRoi.x = roi.x - roi.width / 2;
		  trackRoi.y = roi.y - roi.height / 2;
		  trackRoi.width = roi.width;
		  trackRoi.height = roi.height;
	  }
	  else
	  {
		  trackRoi = roi;
		  cx = roi.x + roi.width / 2;
		  cy = roi.y + roi.height / 2;
	  }

	  int Res = paddRoi(image, trackRoi, padroi, 1.0f);
	  if (Res == -1) {
		  return -1;
	  }

	  cv::Mat roiimg = image(padroi);
	  cv::Mat scharrx, scharry, edge_Scharr, MORPH_CLOSE;
	  std::thread threadX(computeScharrX, std::ref(roiimg), std::ref(scharrx));
	  std::thread threadY(computeScharrY, std::ref(roiimg), std::ref(scharry));
	  threadX.join();
	  threadY.join();
	  edge_Scharr = scharrx + scharry;


	  cv::threshold(edge_Scharr, MORPH_CLOSE, 200, 255, cv::THRESH_BINARY);
	  cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	  cv::dilate(MORPH_CLOSE, MORPH_CLOSE, kernel1);
	  //cv::imshow("MORPH_CLOSE", MORPH_CLOSE);
	  //cv::waitKey(1000);
	  std::vector<std::vector<cv::Point>> contours;
	  std::vector<cv::Vec4i> hierarchy;
	  cv::findContours(MORPH_CLOSE, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	  if (contours.empty()) {
		  return -1;
	  }
	  cv::Rect boundingRect, outbd;
	  float mincentrDist = 10000;
	  if (contours.size() > 0) {

		  for (const auto& cont : contours) {
			  double area = cv::contourArea(cont);
			  if (area > contourAreaThead) {
				  boundingRect = cv::boundingRect(cont);

				  //cv::rectangle(roiimg, boundingRect, cv::Scalar(255, 0, 0), 1);
				  // ӳ���ԭͼ
				  float bcx = padroi.x + boundingRect.x + boundingRect.width / 2;
				  float bcy = padroi.y + boundingRect.y + boundingRect.height / 2;
				  // �������
				  float centDist = std::abs(bcx - cx) + std::abs(bcy - cy);
				  if (centDist < mincentrDist) {
					  mincentrDist = centDist;
					  outbd = boundingRect;
				  }



			  }
		  }

		  // ӳ�䵽ԭͼ
		  if (!outbd.empty()) {
			  cv::Rect oribxy;

			  oribxy.x = padroi.x + outbd.x;
			  oribxy.y = padroi.y + outbd.y;
			  oribxy.width = outbd.width;
			  oribxy.height = outbd.height;
			  
			  outRoi = oribxy;
			  return 0;
		  }
		  else {
			  return -1;
		  }



	  }
	  else {
		  return -1;
	  }



}



cv::Rect DETECTTRACK::update(cv::Mat& image) {
	// ֱ�ӷ��ذ汾
	// ȥ���������

	// �ж��Ƿ��ǻҶ�ͼ��������ǽ��лҶ�ת��
	int numChannels = image.channels();
	if (numChannels == 3) {
		cv::cvtColor(image, image, cv::COLOR_BGR2GRAY);
	}

	cv::Mat mean, stddev;
	cv::meanStdDev(image, mean, stddev);
	////std::cout << "image mean::" << mean << "  stddev::" << stddev << std::endl;


	// ���������
	std::vector<std::vector<cv::Point>> out_contours;
	cv::Mat edge_Scharr2, tophat;
	//get_sky_roi(image, out_contours, edge_Scharr2);
	std::vector<cv::KeyPoint> keypoints;
	get_sky_roi(image, out_contours, edge_Scharr2, tophat, keypoints);
	// �ж�����������Ƿ�Ϊ�գ����Ϊ��ֱ���Ƴ�
	if (out_contours.empty()) {
		////std::cout << "........out_contours is empty........." << std::endl;
		return cv::Rect(0, 0, 0, 0);
	}


	// ���������������Ŀ��
	std::vector<cv::Rect> trackes = get_sky_ob(out_contours, edge_Scharr2, tophat,keypoints,0);
	////std::cout << "trackes.size()::" << trackes.size() <<std::endl;
	if (trackes.empty()) {
		return cv::Rect(0, 0, 0, 0);
	}

	// ���к�ѡĿ������켣׷�ٺͶ�֡����
	TrackingResult tresult = centTrack_->update(trackes);
	// ���û��Ŀ��Ҳֱ���˳�
	if (tresult.objects.empty()) {
		return cv::Rect(0, 0, 0, 0);
	}
	std::unordered_map<int, int> frameCount = tresult.frameCount;
	std::unordered_map<int, cv::Rect> outrects = tresult.outrects;
	std::unordered_map<int, cv::Point> objects = tresult.objects;

	int maxframe = 0;
	int maxframekey;
	for (auto it = frameCount.begin(); it != frameCount.end(); it++) {
		int keyFrame = it->first;
		int valFrame = it->second;
		if (valFrame >= maxframe) {
			maxframe = valFrame;
			maxframekey = keyFrame;

		}
	}
	////std::cout << "frameThresh:" << frameThresh << std::endl;
	////std::cout << "maxframekey:" << maxframekey << ";maxframe:" << maxframe << std::endl;
	
	// ����10֡���ϲ�����Ŀ��  ������Ը��� 
	if (objects.size() > 0 && maxframe > frameThresh) {

		
		if (flag == 0) {
			flag += 1;
			cv::Point betterob = objects[maxframekey];
			cv::Rect betterrect = outrects[maxframekey];

			// update
			preimg = image;
			pre_track = betterrect;
			precentr = betterob;
			return betterrect;

		}
		else {
			cv::Point betterob = objects[maxframekey];
			cv::Rect betterrect = outrects[maxframekey];
			////std::cout << "betterrect::" << betterrect << std::endl;

			int bettercount = frameCount[maxframekey];
			////std::cout << "bettercount:::" << bettercount << std::endl;

			//pre_track = betterrect;
			//preimg = image;
			//precentr = betterob;
			//return betterrect;
			double dis_val = calRectDist(pre_track, betterrect);
			if (dis_val > 10) {
				MissNum++;
				////std::cout << "......distance is to long dis_val > 10 ......" << std::endl;
				if (MissNum > MissNumThread) {
					////std::cout << "lloss num ::" << MissNumThread << std::endl;
					flag = 0;
				}
				return cv::Rect(0, 0, 0, 0);
			}
			else {
				pre_track = betterrect;
				preimg = image;
				precentr = betterob;
				return betterrect;
			}


		}

	}
	else {
		return cv::Rect(0, 0, 0, 0);
	}


}


int DETECTTRACK::updateVectRec(cv::Mat& image, std::vector<cv::Rect>& OutRects) {

	std::vector<cv::Rect> trackes,UAVObjects, BalloonObjects;

		
		Cerror = detector_->detectObjects(image,UAVObjects, BalloonObjects);
		std::cout<<"Cerror:::"<<Cerror<<std::endl;
		if (Cerror == -1) {
			////std::cout << "..........Cerror -1..........." << std::endl;
			return -1;
		}
	
	if (!UAVObjects.empty()) {
		for (const auto obj : UAVObjects) {
			trackes.push_back(obj);
		}
	}
	if (!BalloonObjects.empty()) {
		for (const auto obj : BalloonObjects) {
			trackes.push_back(obj);
		}
	}
	OutRects = trackes;
	std::cout<<"trackes:::"<<trackes.size()<<std::endl;
	std::cout<<"OutRects:::"<<OutRects.size()<<std::endl;
	return 0;
}


cv::Rect DETECTTRACK::updateTwo(cv::Mat& image){
	// 1. ��һ�׶�Ŀ���� ��һ����־��ʾ���ڴ��ڵڼ��׶�
	// 2. ÿ���׶εĽ��롢�˳�������ʲô��
	//     ��һ�׶ν��������� û��Ŀ�ꣻ �˳��������ҵ�Ŀ��
	//     �ڶ��׶ν��������� �ҵ�Ŀ�ꣻ �˳�������Ŀ�궪ʧ������ʧ
	// 

	// û��Ŀ��ʱ
	int Res;
	////std::cout << "NoHaveOb::" << NoHaveOb << std::endl;
	if (NoHaveOb) {
		if (track_det_flag) {
			cv::Rect trackRoi, padroi, outR;
			trackRoi = kcfTrack_->_roi;

			int Res = paddRoi(image, trackRoi, padroi, 3.0f);
			if (Res == -1) {
				return cv::Rect(0, 0, 0, 0);
			}
			Res = roiDetect(image, padroi, outR);
			if (Res == -1) {
				return cv::Rect(0, 0, 0, 0);
			}
			float dis = std::abs(outR.width - trackRoi.width) + std::abs(outR.height - trackRoi.height);
			float disThes = 0.3*(trackRoi.width + trackRoi.height);
			if (dis < disThes) {
				NoHaveOb = false;
				return 	outR;
			}
			else
			{
				track_det_lose_num += 0;
			}


			if (track_det_lose_num > 3) {

				track_det_flag = false;
				track_det_lose_num = 0;
			}
		}

		cv::Mat edge_Scharr2, imagecopy;
		imagecopy = image.clone();
		int w = image.cols / 2;
		int h = image.rows / 2;
		cv::resize(image, imagecopy, cv::Size(w,h));

		cv::Rect orc,outObRect;
		orc = update(imagecopy);
		outObRect.x = orc.x * 2 -2;
		outObRect.y = orc.y * 2 -2 ;
		outObRect.width = orc.width * 2+4;
		outObRect.height = orc.height * 2+4;

		////std::cout << "outObRect:::" << outObRect << std::endl;
		if (outObRect.width > 0 && outObRect.height > 0) {
			FindObNum += 1;

			////std::cout << "FindObNum::" << FindObNum << std::endl;
			// �ȶ�frameThresh֡��ȷ����Ŀ��
			if (FindObNum > frameThresh) {
				// ȷ��ʱĿ���ı�NoHaveOb״̬
				////std::cout << "................kcfTrack.init..................."<< std::endl;
				NoHaveOb = false;
				//׷�ٿ�ʼ��ʼ��
				bool HOG = false;
				bool FIXEDWINDOW = true;
				bool MULTISCALE = false;
				bool SILENT = false;
				bool LAB = false;
				// Create KCFTracker object




				kcfTrack_->init(outObRect, image);				
			}
		
			return 	outObRect;
			


		}
		else
		{
			FindObNum = 0;
			return cv::Rect(0, 0, 0, 0);
		}
		
		

	}
	else {
		// ����׷��״̬
		FindObNum = 0;
		////std::cout << ".............kcfTrack.............." << std::endl;
		cv::Rect kckOutObRect;
		Res = kcfTrack_->update(image, kckOutObRect);

		// ��ض�̫���˳�׷�� 
		// NoHaveOb״̬�ı�
		// ���³�ʼ��׷��Ŀ��
		if (kcfTrack_->PSR < 100) {
			NoHaveOb = true;
			track_det_flag = true;
		}
		return kckOutObRect;
	}

	
}


cv::Rect DETECTTRACK::updateTwoMode(cv::Mat& image, cv::Rect intRect) {
		cv::Rect outRect;
		cv::Rect newRoiRect;
		newRoiRect.x = intRect.x - intRect.width;
		newRoiRect.y = intRect.y - intRect.height;
		if (newRoiRect.x < 0)newRoiRect.x = 0;
		if (newRoiRect.y < 0)newRoiRect.y = 0;
		int rLowX = newRoiRect.x + intRect.width * 3;
		int rLowY = newRoiRect.y + intRect.height * 3;
		if (rLowX > image.rows)rLowX = image.rows;
		if (rLowY > image.cols)rLowY = image.cols;
		newRoiRect.width = rLowX - newRoiRect.x;
		newRoiRect.height = rLowY - newRoiRect.y;

		// �۳�����
		cv::Mat img = image(newRoiRect);
		int centRoix = img.rows / 2;
		int centRoiy = img.cols / 2;

		// ����������
		cv::Mat scharx, schary, scharxy;
		computeScharrX(img, scharx);
		computeScharrY(img, schary);

		scharxy = scharx + schary;
		//���Ŀ��
		cv::Mat outScharr;
		cv::threshold(scharxy, outScharr, 200, 255, cv::THRESH_BINARY);
		// ......................... get ob..................................................
		cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
		cv::morphologyEx(outScharr, outScharr, cv::MORPH_CLOSE, kernel);
		//cv::imshow("outScharr", outScharr);
		std::vector<std::vector<cv::Point>> contours;
		cv::findContours(outScharr, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		// �����Ŀ��   �����Ŀ��
		if (!contours.empty()) {

			cv::Rect bestRect; 
			int mindist = 10000;

			for (const auto& cont : contours) {
				// ѡһ��������ĵĿ���ΪĿ��
				cv::Rect boundingRect = cv::boundingRect(cont);
				int centBoundx = boundingRect.x + (boundingRect.width / 2);
				int centBoundy = boundingRect.y + boundingRect.height / 2;

				float dist = std::abs(centBoundx - centRoix) + std::abs(centBoundy - centRoiy);
				if (dist < mindist) {
					mindist = dist;
					bestRect = boundingRect;
				}
				else {
					// ��ֹdist̫�󣬷���bestRectΪ�յ��±���
					mindist = 10000;
					bestRect = cv::Rect(0, 0, 0, 0);
				}

			}
			// �ҵ�Ŀ����Ŀ�괫��׷��״̬
			// ��Ŀ��ӳ���ԭͼ
			cv::Rect imageBestRect;
			imageBestRect.x = newRoiRect.x + bestRect.x;
			imageBestRect.y = newRoiRect.y + bestRect.y;
			imageBestRect.width = bestRect.width;
			imageBestRect.height = bestRect.height;

			// ׷�ٳ�ʼ��
			kcfTrack_->init(imageBestRect, image);
			// ״̬����
			flag = false; //�˳���λ��ģʽ
			NoHaveOb = false;//�ҵ�Ŀ�� ����׷�ٵڶ��׶�


			// ��Ŀ�귵��
			outRect = imageBestRect;
		}
		else {
			// ���û�ҵ�ֱ�ӷ���ԭ�����������
			outRect = intRect;
		}

		return outRect;
}

int DETECTTRACK::WarningMode(cv::Mat& img, cv::Rect& inRect, std::vector<cv::Rect>& outRect, int flag, float sensorInfo[2]) {
	// ģʽflag0 ����  1��ѡ 2���� 3.�Զ����һ��׷��һ��
	// 0 ���ģʽ
	int Res;
	FrameInfo frameif;
	
	AlgorObjectArray resultIN;
	AlgorObjectArray resultOUT;
	if (flag == 0) {
		////std::cout << ".............detect.............." << std::endl;
		std::vector<cv::Rect> OutRects;
		Res = updateVectRec(img, OutRects);
		if (Res == -1) {
			return -1;
		}
		outRect = OutRects;
		return 0;
	}
	else if (flag == 1) {
		//std::cout << ".............rect init.............." << std::endl;

		cv::Rect oRect,searchRect,outroi;
		if (inRect.width > 0 && inRect.height > 0) {
			int icx = inRect.x+inRect.width /2;
			int icy = inRect.y+inRect.height /2;
			searchRect.x = icx - 150;
			searchRect.y = icy - 100;
			searchRect.width =  300;
			searchRect.height = 200;

			frameif.img = img;
			resultIN.rec = searchRect;

			Res = kcfTrack_->Algorithm_DoProcess_mode(&frameif, &resultIN, &resultOUT,0);
			if (Res == -1) {
				return -1;
			}
		}
		else {
			////std::cout << ".............is point.............." << std::endl;
			//��ѡ inRectΪ���ĵ�
			searchRect.x = inRect.x - 150;
			searchRect.y = inRect.y - 100;
			searchRect.width =  300;
			searchRect.height = 200;
			////std::cout << "...searchRect..." <<searchRect<< std::endl;
						frameif.img = img;
			resultIN.rec = searchRect;
			Res = kcfTrack_->Algorithm_DoProcess_mode(&frameif, &resultIN, &resultOUT,0);
			
			if (Res == -1) {
				return -1;
			}
		}
		return 0;
	}
	else if (flag == 2) {
		// 2. ��ʼִ��׷��
		////std::cout << ".............kcfTrack.............." << std::endl;
	cv::Rect kckOutObRect;
		//Res = kcfTrack_->detectRect(img, kckOutObRect);
		frameif.img = img;

		Res = kcfTrack_->Algorithm_DoProcess_mode(&frameif, &resultIN, &resultOUT,1);
		if (Res == -1) {
			return -1;
	
		}
		else{
		
			kckOutObRect = resultOUT.rec;
			preOutObRect = kckOutObRect;
			outRect.push_back(kckOutObRect);
			return 0;
		}

	}
	else if (flag == 3) {
		return 0;
	}
	else
	{

		return -1;
	}
	return 0;
}

int DETECTTRACK::AutoMode(cv::Mat& img, cv::Rect& inRect, std::vector<cv::Rect>& outRect, std::vector<std::vector<cv::Point>>& filterContours,int flag,float sensorInfo[2], bool imgUsedGd){

	int Res;
	FrameInfo frameif;
	
	AlgorObjectArray resultIN;
	AlgorObjectArray resultOUT;
	if (flag == 0) {
		//std::cout << ".............detect.............." << std::endl;
		std::vector<cv::Rect> OutRects;
		Res = updateVectRec(img, OutRects);
		if (Res == -1) {
			return -1;
		}
		outRect = OutRects;
		return 0;
	}
	else if (flag == 1) {
		//std::cout << ".............rect init.............." << std::endl;
		// 1. ׷�ٳ�ʼ��
		// �����0ģʽ�ļ��Ŀ� ���ߵ�ѡ�Ŀ�

		////std::cout << "inRect:" << inRect << std::endl;
		cv::Rect oRect,searchRect,outroi;
		if (inRect.width > 0 && inRect.height > 0) {

			int icx = inRect.x+inRect.width /2;
			int icy = inRect.y+inRect.height /2;
			searchRect.x = icx - 150;
			searchRect.y = icy - 100;
			searchRect.width =  300;
			searchRect.height = 200;

			frameif.img = img;
			resultIN.rec = searchRect;

			Res = kcfTrack_->Algorithm_DoProcess_mode(&frameif, &resultIN, &resultOUT,0);
			if (Res == -1) {
				return -1;
			}
		}
		else {
			//std::cout << ".............is point.............." << std::endl;
			//��ѡ inRectΪ���ĵ�
			searchRect.x = inRect.x - 150;
			searchRect.y = inRect.y - 100;
			searchRect.width =  300;
			searchRect.height = 200;
			//std::cout << "...searchRect..." <<searchRect<< std::endl;
						frameif.img = img;
			resultIN.rec = searchRect;
			Res = kcfTrack_->Algorithm_DoProcess_mode(&frameif, &resultIN, &resultOUT,0);
			
			if (Res == -1) {
				return -1;
			}
		}
		return 0;
	}
	else if (flag == 2) {

		

		cv::Rect kckOutObRect;
		frameif.img = img;
		Res = kcfTrack_->Algorithm_DoProcess_mode(&frameif, &resultIN, &resultOUT,1);
		if (Res == -1) {
			return -1;
	
		}
		else{
		
			kckOutObRect = resultOUT.rec;
			preOutObRect = kckOutObRect;
			outRect.push_back(kckOutObRect);
			if(imgUsedGd){
				Golbaldetect = true;
				// 把这一帧的结果保存下来
				GolbalFrameRect = kckOutObRect;
			}
			// 如果时在全局检测之后 且传入了轮廓  计算在那一帧的框是否在干扰区域中 如果在退出
			if(Golbaldetect && !filterContours.empty()){
				//判断中心是否在沦落内部
				cv::Point cenp;
				cenp.x = int(GolbalFrameRect.x+GolbalFrameRect.width/2);
				cenp.y = int(GolbalFrameRect.y+GolbalFrameRect.height/2);
				// 判断中心点是否在轮廓中心
				if(isPointInsideContours(cenp, filterContours)){
					return -1;
				}
			}

			return 0;
		}

	}
	else if (flag == 3) {
		return 0;
	}
	else
	{

		return -1;
	}
	return 0;
}

// int DETECTTRACK::GetFilterContours(cv::Mat& img, std::vector<std::vector<cv::Point>>& filterContours){
// 	std::vector<std::vector<cv::Point>> fc;
// 	Cerror = detector_->detectObjects(img,fc);
// 	if (Cerror == -1) {
// 		//std::cout << "..........Cerror -1..........." << std::endl;
// 		return -1;
// 	}
// 	if(fc.empty()){
// 		return -1;
// 	}

// 	filterContours = fc;
// 	return 0;
// }


double DETECTTRACK::calRectDist(cv::Rect& pre_track, cv::Rect& betterob) {
	// distance
// �ж���һ֡Ŀ��ͱ�֡��������Ŀ���Ƿ񳬳�����
	int px, py, pw, ph;
	std::tie(px, py, pw, ph) = std::make_tuple(pre_track.x, pre_track.y, pre_track.width, pre_track.height);
	int pcx = px + pw / 2;
	int pcy = py + ph / 2;

	int bcx = betterob.x;
	int bcy = betterob.y;
	int dis = abs(bcx - pcx) + abs(bcy - pcy);
	double dis_val = static_cast<double>(dis) / (pw + ph);
	////std::cout << "dis_val::" << dis_val << std::endl;
	return dis_val;
}

float DETECTTRACK::getPSR() {
	return kcfTrack_->PSR;
}
DETECTTRACK::~DETECTTRACK() {

}

