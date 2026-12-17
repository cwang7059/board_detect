#pragma once
#pragma once
#ifndef _CENTROID_TRACKING_H_
#define _CENTROID_TRACKING_H_

#include <unordered_map>
#include <vector>
#include <opencv2/opencv.hpp>

class TrackingResult {
public:
	std::unordered_map<int, cv::Point> objects;
	std::unordered_map<int, int> disappeared;
	std::unordered_map<int, int> frameCount;
	std::unordered_map<int, cv::Point> dxdy;
	std::unordered_map<int, cv::Rect> outrects;
};

class CentroidTracking {
public:
	CentroidTracking(int maxDisappeared = 30, double distanceThreshold = 100);
	~CentroidTracking();

	void registerObject(const cv::Point& centroid, const cv::Rect& rect);
	void dergisterObject(int objectID);
	TrackingResult update(const std::vector<cv::Rect>& rects);



private:
	int maxDisappeared;
	int nextObjectId;
	double distanceThreshold=300;
	std::unordered_map<int, cv::Point> objects;// 自动管理内存
	std::unordered_map<int, int> disappeared;
	std::unordered_map<int, int> frameCount;
	std::unordered_map<int, cv::Point> dxdy;
	std::unordered_map<int, cv::Rect> outrects;
};

#endif  // CENTROID_TRACKING_H
