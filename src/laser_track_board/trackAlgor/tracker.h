#pragma once
#include <opencv2/opencv.hpp>
#include <string>

class Tracker
{
public:
	Tracker() {}
	virtual  ~Tracker() { }

	virtual int init(const cv::Rect &roi, cv::Mat& image) = 0;
	virtual int  update(cv::Mat& image, cv::Rect& outRect) = 0;


protected:
	cv::Rect_<float> _roi;
};
