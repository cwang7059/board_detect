#include "CloudObjectDetector.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <opencv2/core/core.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <math.h>
#include <Eigen/Dense>
#include <chrono>

using namespace std;
using namespace cv;
using namespace Eigen;
using namespace std::chrono;

CloudObjectDetector::CloudObjectDetector(int &Cerror)
{
	Cerror = 0;
	// Load config.ini file
	std::ifstream configFile("CloudObjectDetector.ini");
	if (configFile.is_open())
	{
		std::string line;
		while (std::getline(configFile, line))
		{
			std::istringstream iss(line);
			std::string key, value;
			if (std::getline(iss, key, '=') && std::getline(iss, value))
			{
				// Set private variables based on config values
				if (key == "FAST_threshold")
				{
					try
					{
						FAST_threshold = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "FAST_threshold 参数异常" << e.what() << '\n';
					}
				}
				else if (key == "FAST_threshold_L")
				{
					try
					{
						FAST_threshold_L = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "FAST_threshold_L 参数异常" << e.what() << '\n';
					}
				}
				else if (key == "FAST_threshold_H")
				{
					try
					{
						FAST_threshold_H = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "FAST_threshold_H 参数异常" << e.what() << '\n';
					}
				}
				else if (key == "contours_binary_thr")
				{
					try
					{
						contours_binary_thr = std::stoi(value);
						if ((contours_binary_thr >= 255) || (contours_binary_thr <= 0))
						{
							Cerror = -1;
							std::cerr << "contours_binary_thr 参数异常: it should be a int in (0, 255]. " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "contours_binary_thr 参数异常: it should be a int in (0, 255]. " << e.what() << '\n';
					}
				}
				else if (key == "kpnum_thr")
				{
					try
					{
						kpnum_thr = std::stoi(value);
						if ((kpnum_thr > 100) || (contours_binary_thr <= 0))
						{
							Cerror = -1;
							std::cerr << "kpnum_thr 参数异常: it should be a int in (0, 100]. " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "kpnum_thr 参数异常: it should be a int in (0, 100]. " << e.what() << '\n';
					}
				}
				else if (key == "keypoints_num_L_thr")
				{
					try
					{
						keypoints_num_L_thr = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "keypoints_num_L_thr 参数异常: it should be a int. " << e.what() << '\n';
					}
				}
				else if (key == "keypoints_num_M_thr")
				{
					try
					{
						keypoints_num_M_thr = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "keypoints_num_M_thr 参数异常: it should be a int. " << e.what() << '\n';
					}
				}
				else if (key == "Balloon_shape_ratio_thr")
				{
					try
					{
						Balloon_shape_ratio_thr = std::stod(value);
						if ((Balloon_shape_ratio_thr <= 0) || (Balloon_shape_ratio_thr > 1))
						{
							Cerror = -1;
							std::cerr << "Balloon_shape_ratio_thr 参数异常: it should be a double in (0, 1). " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "Balloon_shape_ratio_thr 参数异常: it should be a double in (0, 1). " << '\n';
					}
				}
				else if (key == "UAV_shape_ratio_thr")
				{
					try
					{
						UAV_shape_ratio_thr = std::stod(value);
						if ((UAV_shape_ratio_thr <= 0) || (UAV_shape_ratio_thr > 1))
						{
							Cerror = -1;
							std::cerr << "UAV_shape_ratio_thr 参数异常: it should be a double in (0, 1). " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "UAV_shape_ratio_thr 参数异常: it should be a double in (0, 1). " << '\n';
					}
				}
				else if (key == "aspect_ratio_thr_L")
				{
					try
					{
						aspect_ratio_thr_L = std::stod(value);
						if ((aspect_ratio_thr_L <= 0))
						{
							Cerror = -1;
							std::cerr << "aspect_ratio_thr_L 参数异常: it should be a ge 0. " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "aspect_ratio_thr_L 参数异常: it should be a ge 0. " << '\n';
					}
				}
				else if (key == "aspect_ratio_thr_H")
				{
					try
					{
						aspect_ratio_thr_H = std::stod(value);
						if ((aspect_ratio_thr_H <= aspect_ratio_thr_L))
						{
							Cerror = -1;
							std::cerr << "aspect_ratio_thr_H 参数异常: it should be a ge aspect_ratio_thr_L. " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "aspect_ratio_thr_H 参数异常: it should be a ge aspect_ratio_thr_L. " << '\n';
					}
				}
				else if (key == "kp_pixel_bright")
				{
					try
					{
						kp_pixel_bright = std::stoi(value);
						if ((kp_pixel_bright > 255) || (kp_pixel_bright < 0))
						{
							Cerror = -1;
							std::cerr << "kp_pixel_bright 参数异常: it should be a int in [0, 255]. " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "kp_pixel_bright 参数异常: it should be a int in [0, 255]. " << e.what() << '\n';
					}
				}
				else if (key == "boost")
				{
					try
					{
						boost = (value == "true");
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "boost 参数异常: it should be true or false. " << e.what() << '\n';
					}
				}
				else if (key == "deniose")
				{
					try
					{
						deniose = (value == "true");
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "deniose 参数异常: it should be true or false. " << e.what() << '\n';
					}
				}
				else if (key == "autoFPRestrain")
				{
					try
					{
						autoFPRestrain = (value == "true");
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "autoFPRestrain 参数异常: it should be true or false. " << e.what() << '\n';
					}
				}
				else if (key == "debug")
				{
					try
					{
						debug = (value == "true");
					}
					catch (const std::invalid_argument &e)
					{
						Cerror = -1;
						std::cerr << "debug 参数异常: it should be true or false. " << e.what() << '\n';
					}
				}
			}
		}
		configFile.close();
	}
	else
	{
		Cerror = -1;
		//std::cout << "Failed to open config.ini file." << std::endl;
	}

	state_error = Cerror;

	if (debug)
	{
		std::cout << "Init state is : " << state_error << " (Return 0 for success; otherwise, indicate failure.)" << std::endl;
		std::cout << "FAST_threshold : " << FAST_threshold << std::endl;
		std::cout << "FAST_threshold_H : " << FAST_threshold_H << std::endl;
		std::cout << "FAST_threshold_L : " << FAST_threshold_L << std::endl;
		std::cout << "Balloon_shape_ratio_thr : " << Balloon_shape_ratio_thr << std::endl;
		std::cout << "UAV_shape_ratio_thr : " << UAV_shape_ratio_thr << std::endl;
		std::cout << "aspect_ratio_thr_L : " << aspect_ratio_thr_L << std::endl;
		std::cout << "aspect_ratio_thr_H : " << aspect_ratio_thr_H << std::endl;
		std::cout << "contours_binary_thr : " << contours_binary_thr << std::endl;
		std::cout << "keypoints_num_L_thr : " << keypoints_num_L_thr << std::endl;
		std::cout << "keypoints_num_M_thr : " << keypoints_num_M_thr << std::endl;
		std::cout << "kp_pixel_bright : " << kp_pixel_bright << std::endl;
		std::cout << "enhance mode : " << boost << std::endl;
		std::cout << "deniose : " << deniose << std::endl;
		std::cout << "autoFPRestrain : " << autoFPRestrain << std::endl;
	}
}

void CloudObjectDetector::removeDuplicateRects(std::vector<cv::Rect> &rects)
{
	std::sort(rects.begin(), rects.end(), compareRects);
	auto newEnd = std::unique(rects.begin(), rects.end(), isSameRect);

	rects.erase(newEnd, rects.end());
}

std::vector<double> CloudObjectDetector::convolution(const cv::Mat &image, const std::vector<cv::KeyPoint> &pts, const cv::Mat &kernal)
{
	double pixSum = 0;
	vector<double> grad;
	for (size_t i = 0; i < pts.size(); i++)
	{
		int row = floor(pts[i].pt.y);
		int col = floor(pts[i].pt.x);
		// the pixel locates in the middle of the kernal
		for (int k = 0; k < kernal.rows; k++)
			for (int l = 0; l < kernal.cols; l++)
				pixSum += kernal.at<double>(k, l) * double(image.at<uchar>(k + row - 1, l + col - 1));
		grad.push_back(abs(pixSum));
		pixSum = 0;
	}

	return grad;
}

void CloudObjectDetector::efficientGoodFeaturesToTrack(InputArray _image, int fast_thr, std::vector<cv::KeyPoint> &_keypoints, int maxCorners, double minDistance, const std::vector<std::vector<cv::Point>> &excludedContours)
{
	Mat image = _image.getMat();
	if (image.empty())
		return;
	cv::KeyPoint keypoint;
	vector<cv::KeyPoint> keypoints;
	cv::FAST(image, keypoints, fast_thr, true);
	// //std::cout << "ori keypoints size: " << keypoints.size() << std::endl;

	// if (keypoints.size() < keypoints_num_L_thr)
	// {
	// 	keypoints.clear();
	// 	cv::FAST(image, keypoints, FAST_threshold_L, true);
	// 	// //std::cout << "more keypoints size: " << keypoints.size() << std::endl;
	// }
	// else if (keypoints.size() > keypoints_num_M_thr)
	// {
	// 	keypoints.clear();
	// 	cv::FAST(image, keypoints, FAST_threshold_H, true);
	// 	// //std::cout << "fewer keypoints size: " << keypoints.size() << std::endl;
	// }

	if (autoFPRestrain)
	{
		keypoints.erase(std::remove_if(keypoints.begin(), keypoints.end(), [&excludedContours](const cv::KeyPoint &kp)
									   {
										   for (const auto &contour : excludedContours)
										   {
											   // std::cout << "pointPolygonTest: " << cv::pointPolygonTest(contour, kp.pt, true) << std::endl;
											   if ((cv::pointPolygonTest(contour, kp.pt, true) > -100))
											   {
												   return true; // 点在轮廓内部或边上，将其排除
											   }
										   }
										   return false; // 点在轮廓外部，保留该点
									   }),
						keypoints.end());
	}
	else
	{
		keypoints.erase(std::remove_if(keypoints.begin(), keypoints.end(), [&excludedContours](const cv::KeyPoint &kp)
									   {
										   for (const auto &contour : excludedContours)
										   {
											   // std::cout << "pointPolygonTest: " << cv::pointPolygonTest(contour, kp.pt, true) << std::endl;
											   if (cv::pointPolygonTest(contour, kp.pt, true) >= 0)
											   {
												   return true; // 点在轮廓内部或边上，将其排除
											   }
										   }
										   return false; // 点在轮廓外部，保留该点
									   }),
						keypoints.end());
	}

	if (debug)
	{
		//std::cout << "keypoints size: " << keypoints.size() << std::endl;
	}

	if (keypoints.empty())
		return;

	cv::Mat kernal_x = (cv::Mat_<double>(3, 3) << -1, 0, 1, -2, 0, 2, -1, 0, 1);
	cv::Mat kernal_y = (cv::Mat_<double>(3, 3) << -1, -2, -1, 0, 0, 0, 1, 2, 1);
	vector<double> grad_x;
	vector<double> grad_y;
	grad_x = convolution(image, keypoints, kernal_x);
	grad_y = convolution(image, keypoints, kernal_y);

	// 2. minMaxLoc
	vector<pair<int, double>> eigens;
	for (size_t i = 0; i < grad_x.size(); i++)
	{
		Eigen::Matrix2d cov;
		cov(0, 0) = grad_x[i] * grad_x[i];
		cov(0, 1) = grad_x[i] * grad_y[i];
		cov(1, 0) = grad_x[i] * grad_y[i];
		cov(1, 1) = grad_y[i] * grad_y[i];

		EigenSolver<Matrix2d> es(cov);
		Eigen::Vector2cd eig_ = es.eigenvalues();
		Vector2d eig = eig_.real();
		double eg1 = eig(0);
		double eg2 = eig(1);
		if (eg1 >= eg2)
			eigens.push_back(make_pair(i, eg1));
		else
			eigens.push_back(make_pair(i, eg2));
	}

	sort(eigens.begin(), eigens.end(), cmp_by_value);
	vector<cv::KeyPoint> keypoints_;
	for (size_t i = 0; i < eigens.size(); i++)
		keypoints_.push_back(keypoints[eigens[i].first]);

	if (minDistance >= 1)
	{
		int ncorners = 0;
		int w = image.cols;
		int h = image.rows;

		const int cell_size = cvRound(minDistance);
		const int grid_width = (w + cell_size - 1) / cell_size;
		const int grid_height = (h + cell_size - 1) / cell_size;

		std::vector<std::vector<cv::Point2f>> grid(grid_width * grid_height);

		minDistance *= minDistance;

		for (size_t i = 0; i < keypoints_.size(); i++)
		{
			if (keypoints_[i].pt.y < 0 || keypoints_[i].pt.y > image.rows - 1)
				continue;
			if (keypoints_[i].pt.x < 0 || keypoints_[i].pt.x > image.cols - 1)
				continue;
			int y = (int)(keypoints_[i].pt.y);
			int x = (int)(keypoints_[i].pt.x);

			bool good = true;

			int x_cell = x / cell_size;
			int y_cell = y / cell_size;

			int x1 = x_cell - 1;
			int y1 = y_cell - 1;
			int x2 = x_cell + 1;
			int y2 = y_cell + 1;

			// boundary check
			x1 = std::max(0, x1);
			y1 = std::max(0, y1);
			x2 = std::min(grid_width - 1, x2);
			y2 = std::min(grid_height - 1, y2);

			// select feature points satisfy minDistance threshold
			for (int yy = y1; yy <= y2; yy++)
			{
				for (int xx = x1; xx <= x2; xx++)
				{
					std::vector<cv::Point2f> &m = grid[yy * grid_width + xx];

					if (m.size())
					{
						for (size_t j = 0; j < m.size(); j++)
						{
							float dx = x - m[j].x;
							float dy = y - m[j].y;

							if (dx * dx + dy * dy < minDistance)
							{
								good = false;
								goto break_out;
							}
						}
					}
				}
			}

		break_out:

			if (good)
			{
				grid[y_cell * grid_width + x_cell].push_back(cv::Point2f((float)x, (float)y));
				keypoint.pt = cv::Point2f((float)x, (float)y);
				_keypoints.push_back(keypoint);

				++ncorners;

				if (maxCorners > 0 && (int)ncorners == maxCorners)
					break;
			}
		}
	}
	else
	{
		return;
	}
}

std::vector<cv::Point> CloudObjectDetector::findContourOfFeaturePoint(const cv::Point2f &featurePoint, const std::vector<std::vector<cv::Point>> &contours)
{
	std::vector<cv::Point> closestContour;
	double minDistance = std::numeric_limits<double>::max();

	for (const auto &contour : contours)
	{
		double distance = cv::pointPolygonTest(contour, featurePoint, true);
		if (distance == 0)
		{
			minDistance = distance;
			closestContour = contour;
			return closestContour;
		}
		else if (distance >= 0 && distance < minDistance)
		{
			minDistance = distance;
			closestContour = contour;
		}
	}

	return closestContour;
}

std::vector<std::vector<cv::Point>> CloudObjectDetector::findInterferingContours(const cv::Mat &frameGray, const std::vector<std::vector<cv::Point>> &contours, const std::vector<cv::KeyPoint> &keypoints, double minPerimete)
{
	int bottomThreshold50 = frameGray.rows * 0.5;
	int bottomThreshold80 = frameGray.rows * 0.9;
	std::vector<std::vector<cv::Point>> interferingContours;

	for (const auto &contour : contours)
	{
		double perimeter = cv::arcLength(contour, true);
		bool hasPointAbove50 = false;
		bool hasPointAbove80 = false;

		for (const auto &point : contour)
		{
			if (point.y > bottomThreshold50)
				hasPointAbove50 = true;
			if (point.y > bottomThreshold80)
				hasPointAbove80 = true;
		}

		if (hasPointAbove50 && perimeter > 3000)
		{
			interferingContours.push_back(contour);
		}
		if (hasPointAbove80)
		{
			interferingContours.push_back(contour);
		}
	}
	return interferingContours;
}

bool CloudObjectDetector::isKpPixelfiltered(const cv::Point2f &kp, const std::vector<cv::Point> &contour, const cv::Mat &frameGray)
{
	int radius = 1;
	cv::Rect boundingRect = cv::boundingRect(contour);
	bool isSmaller = true;

	int kpX = static_cast<int>(kp.x);
	int kpY = static_cast<int>(kp.y);

	for (int y = boundingRect.y - radius; y <= boundingRect.y + boundingRect.height + radius; ++y)
	{
		for (int x = boundingRect.x - radius; x <= boundingRect.x + boundingRect.width + radius; ++x)
		{
			if (x < 0 || x >= frameGray.cols || y < 0 || y >= frameGray.rows)
				continue;

			if (cv::pointPolygonTest(contour, cv::Point2f(x, y), false) < 0)
			{
				uchar kpPixelValue = frameGray.at<uchar>(kpY, kpX);
				uchar surroundingPixelValue = frameGray.at<uchar>(y, x);
				if (kpPixelValue >= surroundingPixelValue)
				{
					isSmaller = false;
					break;
				}
			}
		}
		if (!isSmaller)
			break;
	}

	return isSmaller;
}

int CloudObjectDetector::detectObjects(const cv::Mat &frame, std::vector<cv::Rect> &UAVObjects, std::vector<cv::Rect> &BalloonObjects)
{

	// if (count < 1300)
	// {
	// 	++count;
	// 	return 0;
	// }

	std::vector<cv::RotatedRect> minboundingRect;
	cv::RotatedRect _minboundingRect;
	UAVObjects.clear();
	BalloonObjects.clear();
	if (frame.empty())
	{
		std::cerr << "The image is empty; please ensure the image is valid" << std::endl;
		state_error = -1;
		return state_error;
	}

	cv::Mat frameGray;
	if (frame.channels() == 3)
	{
		//std::cout << "The image should be in grayscale format, not in BGR (Blue, Green, Red) color space." << std::endl;
		cv::cvtColor(frame, frameGray, cv::COLOR_BGR2GRAY);
	}
	else
	{
		frameGray = frame.clone();
	}
	filteredContours.clear();

	if (deniose)
	{
		cv::medianBlur(frame, frameGray, 3);
	}

	int frameGray_width = frameGray.cols;
	int frameGray_height = frameGray.rows;
	cv::Scalar mean, stddev;
	cv::meanStdDev(frameGray, mean, stddev);

	// //std::cout << "frameGray Mean: " << mean << std::endl;
	// //std::cout << "frameGray Stddev: " << stddev << std::endl;

	// TODO: The next phase requires optimization; it is time-consuming.
	cv::Mat frameX, frameY, frameAbsX, frameAbsY, frameSobel, frameSobelBw, frameSobelBwDilated;
	cv::Sobel(frameGray, frameX, CV_16S, 1, 0);
	cv::Sobel(frameGray, frameY, CV_16S, 0, 1);
	cv::convertScaleAbs(frameX, frameAbsX);
	cv::convertScaleAbs(frameY, frameAbsY);
	cv::addWeighted(frameAbsX, 0.5, frameAbsY, 0.5, 0, frameSobel);
	std::vector<std::vector<cv::Point>> contours, Dilatedcontours;

	auto sstartTime = std::chrono::high_resolution_clock::now();
	if (boost)
	{
		cv::threshold(frameSobel, frameSobelBw, contours_binary_thr, 255, cv::THRESH_BINARY);
		cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	}
	else
	{
		if (stddev[0] < 20)
		{
			int cbr = std::max(static_cast<int>(1.1 * stddev[0]), contours_binary_thr);
			cv::threshold(frameSobel, frameSobelBw, cbr, 255, cv::THRESH_BINARY);
		}
		else
		{
			cv::threshold(frameSobel, frameSobelBw, contours_binary_thr, 255, cv::THRESH_BINARY);
		}

		cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		int c_size = contours.size();
		if (((c_size >= 3000) && (c_size < 6000)) || ((c_size > 6000) && (stddev[0] < 50)))
		{
			contours.clear();
			cv::threshold(frameSobel, frameSobelBw, 50, 255, cv::THRESH_BINARY);
			cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		}
	}

	/*
	// while_count=3，hisi3559 infer time > 200ms
	int while_count = 0;
	int while_contours_binary_thr = contours_binary_thr;
	while (contours.size() > 4000)
	{
		// //std::cout << "Contour size too much " << std::endl;
		contours.clear();
		while_contours_binary_thr += 15;
		cv::threshold(frameSobel, frameSobelBw, while_contours_binary_thr, 255, cv::THRESH_BINARY);
		cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		++while_count;
		if (while_count >= 3)
		{
			break;
		}
	}
	*/

	cv::Mat element = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(50, 50));
	cv::dilate(frameSobelBw, frameSobelBwDilated, element);

	// cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	cv::findContours(frameSobelBwDilated, Dilatedcontours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	auto sendTime = std::chrono::high_resolution_clock::now();
	auto sduration = std::chrono::duration_cast<std::chrono::milliseconds>(sendTime - sstartTime);
	// //std::cout << "threshold time: " << sduration.count() << " ms" << std::endl;
	// //std::cout << "c_size: " << c_size << ", contours size : " << contours.size() << std::endl;

	// if (sduration.count() > 40)
	// {
	// 	// Too many contours (in the evening, there is too much noise)
	// 	contours_binary_thr = 50;
	// }

	std::vector<std::vector<cv::Point>> interferingContours;
	std::vector<cv::KeyPoint> keypoints;
	std::vector<cv::Point2f> filteredKeypoints;
	std::vector<cv::Rect> alldetectedObjects;
	
	if (boost)
	{
		interferingContours = findInterferingContours(frameGray, Dilatedcontours, keypoints, 10000);
		efficientGoodFeaturesToTrack(frameGray, FAST_threshold_L, keypoints, 100, 7, interferingContours);
		if (keypoints.size() >= kpnum_thr)
		{
			int _size = FAST_threshold_L + keypoints.size() - kpnum_thr;
			int _thr = std::min(_size, kpnum_thr);
			keypoints.clear();
			efficientGoodFeaturesToTrack(frameGray, _thr, keypoints, 100, 7, interferingContours);
		}
	}
	else
	{
		efficientGoodFeaturesToTrack(frameGray, FAST_threshold, keypoints, 100, 7, interferingContours);
		int kp = keypoints.size();

		if (kp > kpnum_thr)
		{
			interferingContours = findInterferingContours(frameGray, Dilatedcontours, keypoints, 10000);

			keypoints.clear();
			efficientGoodFeaturesToTrack(frameGray, FAST_threshold, keypoints, 100, 7, interferingContours);
			if (keypoints.size() > kpnum_thr)
			{
				//std::cout << "too much points." << std::endl;
				int _size = FAST_threshold + keypoints.size() - kpnum_thr;
				int _thr = std::min(_size, 50);
				keypoints.clear();
				efficientGoodFeaturesToTrack(frameGray, _thr, keypoints, 100, 7, interferingContours);
			}
			else if (keypoints.size() < kpnum_thr / 2)
			{
				//std::cout << "too less points." << std::endl;
				keypoints.clear();
				efficientGoodFeaturesToTrack(frameGray, FAST_threshold_L, keypoints, 100, 7, interferingContours);
			}
		}
		else if ((kp < 10) && (contours_binary_thr != 50))
		{
			auto _tmp = keypoints;
			keypoints.clear();
			efficientGoodFeaturesToTrack(frameGray, FAST_threshold_L, keypoints, 100, 7, interferingContours);
			if (keypoints.size() >= kpnum_thr)
			{
				int _size = FAST_threshold_L + keypoints.size() - kpnum_thr;
				int _thr = std::min(_size, kpnum_thr);
				keypoints.clear();
				efficientGoodFeaturesToTrack(frameGray, _thr, keypoints, 100, 7, interferingContours);
			}
		}
	}

	int kp_b = std::max(130, static_cast<int>(255 - 3 * stddev[0]));

	if (keypoints.size() == 1 && boost)
	{
		filteredKeypoints.push_back(keypoints[0].pt);
	}
	else
	{
		for (const auto &kp : keypoints)
		{
			if (frameGray.at<uchar>(kp.pt.y, kp.pt.x) <= kp_b)
			{
				filteredKeypoints.push_back(kp.pt);
			}
		}
	}

	for (const auto &kp : filteredKeypoints)
	{
		std::vector<cv::Point> contour = findContourOfFeaturePoint(kp, contours);

		if (!contour.empty() && isKpPixelfiltered(kp, contour, frameGray))
		{
			double area = cv::contourArea(contour);
			double perimeter = cv::arcLength(contour, true);
			double shapeRatio = perimeter != 0 ? 4 * CV_PI * (area / (perimeter * perimeter)) : 0;

			cv::Rect boundingRect = cv::boundingRect(contour);
			// _minboundingRect = cv::minAreaRect(contour);
			// float angle = _minboundingRect.angle;
			int width, height;

			if (debug)
			{
				alldetectedObjects.push_back(boundingRect);
				// minboundingRect.push_back(_minboundingRect);
			}

			// if (angle < 45)
			// {
			// 	width = _minboundingRect.size.width;
			// 	height = _minboundingRect.size.height;
			// }
			// else if (angle >= 45)
			// {
			// 	width = _minboundingRect.size.height;
			// 	height = _minboundingRect.size.width;
			// }
			width = boundingRect.width;
			height = boundingRect.height;
			auto mins = std::abs(height - width);

			float aspectRatio = static_cast<float>(width) / height;
			int centry_x = boundingRect.x + boundingRect.width / 2;
			int centry_y = boundingRect.y + boundingRect.height / 2;

			// filter out the edges of the image.
			if ((centry_x < frameGray_width - 50) && ((centry_x > 50)) && (centry_y < frameGray_height - 50) && (centry_y > 50))
			{
				if (width < 90 && shapeRatio >= UAV_shape_ratio_thr && aspectRatio <= aspect_ratio_thr_H && aspectRatio >= aspect_ratio_thr_L)
				{
					UAVObjects.push_back(boundingRect);
				}
				else if (width <= 9 && height < 9 && aspectRatio > 1.3)
				{
					UAVObjects.push_back(boundingRect); // if the canditate targets are small.
				}
				else if (width <= 5 && height <= 5 && aspectRatio > 1.25)
				{
					UAVObjects.push_back(boundingRect); // if the canditate targets are very small, likely point target, don't use the morphological rules.
				}
				else if (height > 5 && width > 5 && height < 50 && width < 50 && shapeRatio >= Balloon_shape_ratio_thr && mins <= 5)
				{
					BalloonObjects.push_back(boundingRect);
				}
				else if (width <= 9 && height < 9 && boost)
				{
					UAVObjects.push_back(boundingRect);
				}
			}
		}
	}

	int UAVtarget_size = UAVObjects.size();
	int Balloontarget_size = BalloonObjects.size();
	if (UAVtarget_size > 1)
	{
		// filter out the duplicate detectedObjects.
		removeDuplicateRects(UAVObjects);
	}
	if (Balloontarget_size > 1)
	{
		// filter out the duplicate detectedObjects.
		removeDuplicateRects(BalloonObjects);
	}

	if (debug)
	{
		if (alldetectedObjects.size() > 1)
		{
			// filter out the duplicate detectedObjects.
			removeDuplicateRects(alldetectedObjects);
		}

		//std::cout << "contours size : " << contours.size() << std::endl;

		std::string ori_name = std::to_string(count) + "_0origray" + ".png";
		std::string sobel_name = std::to_string(count) + "_1sobel" + ".png";
		std::string sobelbinary_name = std::to_string(count) + "_2sobelbinary" + ".png";
		std::string frameSobelBwDilated_name = std::to_string(count) + "_3frameSobelBwDilated_name" + ".png";
		std::string contours_name = std::to_string(count) + "_4contours" + ".png";
		std::string drawContours_name = std::to_string(count) + "_5contours" + ".png";
		cv::Mat bgr;
		cv::Mat mask = cv::Mat::zeros(frameGray.size(), frameGray.type());
		cv::Mat display = cv::Mat::zeros(frameGray.size(), CV_8UC3);
		cv::imwrite(ori_name, frameGray);
		cv::imwrite(sobel_name, frameSobel);
		cv::imwrite(sobelbinary_name, frameSobelBw);
		cv::imwrite(frameSobelBwDilated_name, frameSobelBwDilated);
		// cv::drawContours(mask, interferingContours, -1, cv::Scalar(255), cv::FILLED);
		std::vector<cv::Scalar> colors;
		colors.push_back(cv::Scalar(0, 0, 255));   // 红色
		colors.push_back(cv::Scalar(0, 255, 0));   // 绿色
		colors.push_back(cv::Scalar(255, 0, 0));   // 蓝色
		colors.push_back(cv::Scalar(0, 255, 255)); // 青色
		colors.push_back(cv::Scalar(255, 0, 255)); // 紫色
		colors.push_back(cv::Scalar(255, 255, 0)); // 黄色
		colors.push_back(cv::Scalar(128, 0, 0));   // 深红色
		colors.push_back(cv::Scalar(0, 128, 0));   // 深绿色
		colors.push_back(cv::Scalar(0, 0, 128));   // 深蓝色
												   // 遍历轮廓并绘制

		cv::bitwise_or(frameGray, mask, frameGray);
		cv::cvtColor(frameGray, bgr, cv::COLOR_GRAY2BGR);
		cv::drawContours(bgr, contours, -1, cv::Scalar(255, 0, 0), 2);
		for (size_t i = 0; i < interferingContours.size(); i++)
		{
			// 从颜色列表中选择颜色
			cv::Scalar color = colors[i % colors.size()];
			// cv::drawContours(bgr, std::vector<std::vector<cv::Point>>{interferingContours[i]}, -1, color, 2);
			cv::drawContours(bgr, std::vector<std::vector<cv::Point>>{interferingContours[i]}, -1, color, cv::FILLED);
		}

		std::string keypoints_size = "keypoints size(green point): " + std::to_string(keypoints.size());
		std::string filteredKeypoints_size = "filteredKeypoints size(yellow point, filterd by pixel brightness): " + std::to_string(filteredKeypoints.size());
		std::string canditate_box = "Candidate box(pink, shape not satisfactory): " + std::to_string(alldetectedObjects.size());
		std::string target_box = "UAV Target(red rect): " + std::to_string(UAVObjects.size()) + ", Balloon Target(light cyan): " + std::to_string(BalloonObjects.size());
		cv::putText(bgr, keypoints_size, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
		cv::putText(bgr, filteredKeypoints_size, cv::Point(10, 75), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
		cv::putText(bgr, canditate_box, cv::Point(10, 120), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
		cv::putText(bgr, target_box, cv::Point(10, 165), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
		for (size_t i = 0; i < keypoints.size(); i++)
		{
			cv::Point center(keypoints[i].pt.x, keypoints[i].pt.y);
			cv::circle(bgr, center, 5, cv::Scalar(0, 255, 0), 10);
		}
		for (size_t i = 0; i < filteredKeypoints.size(); i++)
		{
			cv::Point center(filteredKeypoints[i].x, filteredKeypoints[i].y);
			cv::circle(bgr, center, 5, cv::Scalar(0, 255, 255), 10);
		}
		for (const auto &obj : alldetectedObjects)
		{
			cv::rectangle(bgr, obj, cv::Scalar(255, 0, 255), 2);
			// std::string obj_wh = "width: " + std::to_string(obj.width) + " , height: " + std::to_string(obj.height);
			// cv::putText(bgr, obj_wh, cv::Point(10, 60), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
			//std::cout << "candidate box : width: " << obj.width << " , height: " << obj.height << std::endl;
		}
		// for (const auto &obj : minboundingRect)
		// {
		// 	float angle = obj.angle;
		// 	//std::cout << "candidate box : angle: " << angle << std::endl;
		// 	cv::Point2f rect_points[4];
		// 	obj.points(rect_points);
		// 	for (int j = 0; j < 4; j++)
		// 	{
		// 		cv::line(bgr, rect_points[j], rect_points[(j + 1) % 4], cv::Scalar(0, 255, 0), 5);
		// 	}
		// 	std::string obj_wh = "minwidth: " + std::to_string(obj.size.width) + " , minheight: " + std::to_string(obj.size.height) + " , angle : " + std::to_string(angle);
		// 	cv::putText(bgr, obj_wh, cv::Point(10, 260), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
		// 	//std::cout << "box : minwidth: " << obj.size.width << " , minheight: " << obj.size.height << std::endl;
		// }
		for (const auto &obj : UAVObjects)
		{
			cv::rectangle(bgr, obj, cv::Scalar(0, 0, 255), 2);
			// std::string obj_wh = "width: " + std::to_string(obj.width) + " , height: " + std::to_string(obj.height);
			// cv::putText(bgr, obj_wh, cv::Point(10, 60), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
			//std::cout << "UAV target box : width: " << obj.width << " , height: " << obj.height << std::endl;
		}
		for (const auto &obj : BalloonObjects)
		{
			cv::rectangle(bgr, obj, cv::Scalar(255, 153, 102), 2);
			// std::string obj_wh = "width: " + std::to_string(obj.width) + " , height: " + std::to_string(obj.height);
			// cv::putText(bgr, obj_wh, cv::Point(10, 60), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
			//std::cout << "Balloon target box : width: " << obj.width << " , height: " << obj.height << std::endl;
		}

		cv::imwrite(contours_name, bgr);

		++count;
	}

	return 0;
}

int CloudObjectDetector::detectObjects(const cv::Mat &frame, std::vector<std::vector<cv::Point>> outfilteredContours)
{



	std::vector<cv::RotatedRect> minboundingRect;
	cv::RotatedRect _minboundingRect;

	if (frame.empty())
	{
		std::cerr << "The image is empty; please ensure the image is valid" << std::endl;
		state_error = -1;
		return state_error;
	}

	cv::Mat frameGray;
	if (frame.channels() == 3)
	{
		//std::cout << "The image should be in grayscale format, not in BGR (Blue, Green, Red) color space." << std::endl;
		cv::cvtColor(frame, frameGray, cv::COLOR_BGR2GRAY);
	}
	else
	{
		frameGray = frame.clone();
	}

	// cv::medianBlur(frame, frameGray, 3);

	int frameGray_width = frameGray.cols;
	int frameGray_height = frameGray.rows;
	cv::Scalar mean, stddev;
	cv::meanStdDev(frameGray, mean, stddev);

	cv::Mat frameX, frameY, frameAbsX, frameAbsY, frameSobel, frameSobelBw, frameSobelBwDilated;
	cv::Sobel(frameGray, frameX, CV_16S, 1, 0);
	cv::Sobel(frameGray, frameY, CV_16S, 0, 1);
	cv::convertScaleAbs(frameX, frameAbsX);
	cv::convertScaleAbs(frameY, frameAbsY);
	cv::addWeighted(frameAbsX, 0.5, frameAbsY, 0.5, 0, frameSobel);
	std::vector<std::vector<cv::Point>> contours, Dilatedcontours;

	auto sstartTime = std::chrono::high_resolution_clock::now();
	if (boost)
	{
		cv::threshold(frameSobel, frameSobelBw, contours_binary_thr, 255, cv::THRESH_BINARY);
		cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	}
	else
	{
		if (stddev[0] < 20)
		{
			int cbr = std::max(static_cast<int>(1.1 * stddev[0]), contours_binary_thr);
			cv::threshold(frameSobel, frameSobelBw, cbr, 255, cv::THRESH_BINARY);
		}
		else
		{
			cv::threshold(frameSobel, frameSobelBw, contours_binary_thr, 255, cv::THRESH_BINARY);
		}

		cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		int c_size = contours.size();

		if (((c_size >= 3000) && (c_size < 6000)) || ((c_size > 6000) && (stddev[0] < 50)))
		{
			contours.clear();
			cv::threshold(frameSobel, frameSobelBw, 50, 255, cv::THRESH_BINARY);
			cv::findContours(frameSobelBw, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		}
	}

	cv::Mat element = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(50, 50));
	cv::dilate(frameSobelBw, frameSobelBwDilated, element);

	cv::findContours(frameSobelBwDilated, Dilatedcontours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	auto sendTime = std::chrono::high_resolution_clock::now();
	auto sduration = std::chrono::duration_cast<std::chrono::milliseconds>(sendTime - sstartTime);
	std::vector<std::vector<cv::Point>> interferingContours;
	std::vector<cv::KeyPoint> keypoints;
	std::vector<cv::Point2f> filteredKeypoints;
	std::vector<cv::Rect> alldetectedObjects;

	outfilteredContours = findInterferingContours(frameGray, Dilatedcontours, keypoints, 10000);


	return 0;
}

CloudObjectDetector::~CloudObjectDetector()
{
	//std::cout << "Alg finished." << std::endl;
}