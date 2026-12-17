#pragma once

//#include <cv.h>
#include <math.h>
#include "mycommon.h"
#ifndef _OPENCV_RECTTOOLS_HPP_
#define _OPENCV_RECTTOOLS_HPP_
#endif
#include<opencv2/opencv.hpp>

namespace RectTools
{

	template <typename t>
	inline cv::Vec<t, 2 > center(const cv::Rect_<t> &rect)
	{
		return cv::Vec<t, 2 >(rect.x + rect.width / (t)2, rect.y + rect.height / (t)2);
	}

	template <typename t>
	inline t x2(const cv::Rect_<t> &rect)
	{
		return rect.x + rect.width;
	}

	template <typename t>
	inline t y2(const cv::Rect_<t> &rect)
	{
		return rect.y + rect.height;
	}

	template <typename t>
	inline void resize(cv::Rect_<t> &rect, float scalex, float scaley = 0)
	{
		if (!scaley)scaley = scalex;
		rect.x -= rect.width * (scalex - 1.f) / 2.f;
		rect.width *= scalex;

		rect.y -= rect.height * (scaley - 1.f) / 2.f;
		rect.height *= scaley;

	}

	template <typename t>
	inline void limit(cv::Rect_<t> &rect, cv::Rect_<t> limit)
	{
		if (rect.x + rect.width > limit.x + limit.width)rect.width = (limit.x + limit.width - rect.x);
		if (rect.y + rect.height > limit.y + limit.height)rect.height = (limit.y + limit.height - rect.y);
		if (rect.x < limit.x)
		{
			rect.width -= (limit.x - rect.x);
			rect.x = limit.x;
		}
		if (rect.y < limit.y)
		{
			rect.height -= (limit.y - rect.y);
			rect.y = limit.y;
		}
		if (rect.width < 0)rect.width = 0;
		if (rect.height < 0)rect.height = 0;
	}

	template <typename t>
	inline void limit(cv::Rect_<t> &rect, t width, t height, t x = 0, t y = 0)
	{
		limit(rect, cv::Rect_<t >(x, y, width, height));
	}

	template <typename t>
	inline cv::Rect getBorder(const cv::Rect_<t > &original, cv::Rect_<t > & limited)
	{

		cv::Rect_<t > res;
		res.x = limited.x - original.x;
		res.y = limited.y - original.y;
		res.width = x2(original) - x2(limited);
		res.height = y2(original) - y2(limited);


		return res;
	}

	inline int subwindow(const cv::Mat &in, cv::Mat& out, const cv::Rect & window, int borderType = cv::BORDER_CONSTANT)
	{
		cv::Rect cutWindow;
		cutWindow.x = window.x;
		cutWindow.y = window.y;
		cutWindow.width = window.width;
		cutWindow.height = window.height;

		RectTools::limit(cutWindow, in.cols, in.rows);
		// �����������������ͼ������ôֱ���˳�
		if (cutWindow.height <= 0 || cutWindow.width <= 0) {
			//std::cout << "........box not in img  -1 .........." << std::endl;
			return -1;
		}
		//if (cutWindow.height <= 0 || cutWindow.width <= 0)assert(0); //return cv::Mat(window.height,window.width,in.type(),0) ;
		cv::Rect border = RectTools::getBorder(window, cutWindow);
		if ((border.x < 0 || border.y < 0 || border.width < 0 || border.height < 0)) {
			//std::cout << "border.x < 0 || border.y < 0 || border.width < 0 || border.height < 0)  -1" << std::endl;
			return -1;
		}
		try
		{
			out = in(cutWindow);
		}
		catch(const std::exception& e)
		{
			return -1;
		}
		
		

		
		if (border != cv::Rect(0, 0, 0, 0))
		{
			cv::copyMakeBorder(out, out, border.y, border.height, border.x, border.width, borderType);
		}

		return 0;
	}

	inline cv::Mat getGrayImage(cv::Mat img)
	{
		//cv::cvtColor(img, img, CV_BGR2GRAY);
		img.convertTo(img, CV_32F, 1 / 255.f);
		return img;
	}

	inline int paddRoi(cv::Mat& image, cv::Rect& roi, cv::Rect& newroi, float paddval) {
		////std::cout << "roi::" << roi << std::endl;
		// �Կ����padd  ������ͼƬ�ڲ�
		int cx = roi.x + int(roi.width / 2.0);
		int cy = roi.y + int(roi.height / 2.0);
		newroi.width = roi.width * paddval;
		newroi.height = roi.height * paddval;
		newroi.x = cx - int(newroi.width / 2.0);
		newroi.y = cy - int(newroi.height / 2.0);
		if (newroi.x < 0)newroi.x = 1;
		if (newroi.y < 0)newroi.y = 1;
		double bottomRX = newroi.x + newroi.width;
		double bottemRY = newroi.y + newroi.height;
		if (bottomRX > image.cols)newroi.width = image.cols - (newroi.x + 1);
		if (bottemRY > image.rows)newroi.height = image.rows - (newroi.y + 1);

		if (newroi.width < 0 || newroi.height < 0 || bottomRX<0 || bottemRY<0 || newroi.x> image.cols || newroi.y> image.rows ) {
			return -1;
		}
		return 0;
	}

}

