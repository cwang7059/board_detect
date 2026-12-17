#pragma once
#include <opencv2/opencv.hpp>
#include <vector>
#include <string>

class CloudObjectDetector
{
public:
	typedef std::pair<int, double> PAIR;
	static bool cmp_by_value(const PAIR &lhs, const PAIR &rhs)
	{
		return lhs.second > rhs.second;
	}

	static bool isSameRect(const cv::Rect &a, const cv::Rect &b)
	{
		return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
	}

	static bool compareRects(const cv::Rect &a, const cv::Rect &b)
	{
		if (a.x != b.x)
		{
			return a.x < b.x;
		}
		return a.y < b.y;
	}

	int count = 0;
	std::vector<std::vector<cv::Point>> filteredContours;

	void removeDuplicateRects(std::vector<cv::Rect> &rects); // filter out the duplicate detectedObjects.
	std::vector<double> convolution(const cv::Mat &image, const std::vector<cv::KeyPoint> &pts, const cv::Mat &kernal);
	void efficientGoodFeaturesToTrack(cv::InputArray _image, int fast_thr, std::vector<cv::KeyPoint> &_keypoints, int maxCorners, double minDistance, const std::vector<std::vector<cv::Point>> &excludedContours);
	cv::Ptr<cv::GFTTDetector> createFeatureDetector(int maxCorners, double qualityLevel, double minDistance, int blockSize, int &Cerror);
	std::vector<cv::Point> findContourOfFeaturePoint(const cv::Point2f &featurePoint, const std::vector<std::vector<cv::Point>> &contours);
	std::vector<std::vector<cv::Point>> findInterferingContours(const cv::Mat &frameGray, const std::vector<std::vector<cv::Point>> &contours, const std::vector<cv::KeyPoint> &keypoints, double minPerimete);
	bool isKpPixelfiltered(const cv::Point2f &kp, const std::vector<cv::Point> &contour, const cv::Mat &frameGray);

	/// @brief CloudObjectDetector ini,load hyper params.
	/// @param Cerror: if return 0, ini successful, else error.
	/// @return
	CloudObjectDetector(int &Cerror);

	~CloudObjectDetector();

	/// @brief detect used key points and contours.
	/// @param frame
	/// @param UAVObjects: UAV candidate target box(top-left and wh)
	/// @param BalloonObjects: Balloon candidate target box(top-left and wh)
	/// @return if return 0, infer successful, else error.
	int detectObjects(const cv::Mat &frame, std::vector<cv::Rect> &UAVObjects, std::vector<cv::Rect> &BalloonObjects);
	int detectObjects(const cv::Mat &frame, std::vector<std::vector<cv::Point>> filteredContours);
	float Balloon_shape_ratio_thr = 0.45; // calc the shape of the Balloon candidate target contour (perimeter area ratio), it should be ge 0.5.
	float UAV_shape_ratio_thr = 0.2;	  // calc the shape of the UAV candidate target contour (perimeter area ratio), it should be ge 0.2.
	float aspect_ratio_thr_L = 1.2;		  // calc the candidate target contour(width height ratio), 1.5 < aspectRatio < 5.
	float aspect_ratio_thr_H = 5;		  // calc the candidate target contour(width height ratio), 1.5 < aspectRatio < 5.
	int contours_binary_thr = 20;		  // sobel image binarization threshold, used for extracting contours.
	int kpnum_thr = 20;					  // threshold for the number of keypoints, if it exceeds the threshold, re detect the feature points
	int FAST_threshold = 30;			  // threshold threshold on difference between intensity of the central pixel and pixels of a circle around this pixel.
	int FAST_threshold_L = 10;			  // if FAST_threshold make the keypoints are fewer, use the param to recalc keypoints.
	int FAST_threshold_H = 70;			  // if FAST_threshold make too many  keypoints, use the param to recalc keypoints.
	int keypoints_num_L_thr = 10;		  // min threshold for the number of candidate feature points detected, if fp.size() < keypoints_num_L_thr, we need FAST_threshold_L param and featureDetectorMore to detect more feature points.
	int keypoints_num_M_thr = 100;		  // max threshold for the number of candidate feature points detected, if fp.size() > keypoints_num_M_thr, we need FAST_threshold_H param and featureDetectorMore to fiter out feature points.
	int kp_pixel_bright = 130;			  // usually the target is dark, filtered by pixel threshold, target_pixel < kp_pixel_bright, keep it.
	int state_error = 0;				  // save the state of the alg flow.
	bool boost = false;					  // enhance mode, lower threshold, increase search capability.
	bool deniose = true;				  // use median filter denoise.
	bool autoFPRestrain = false;		  // add some rules to restrain the FP.
	bool debug = false;					  // debug mode: print alg info, incluling the pic.

private:
};