#pragma once
#ifndef _COMMON_H_
#define _COMMON_H_
#include <iostream>
#include <opencv2/opencv.hpp>
#endif
cv::Mat CV_32F2CV_8(cv::Mat& image);
int myOtsu(cv::Mat & src);
int myOtsu(cv::Mat & src, int lowVal, int highVal);
int Hist(cv::Mat& image, cv::Mat& outImg);
void HistShow(cv::Mat& grayImage);
cv::Mat medianBlur(cv::Mat& image, int ksize);
double evaluateShape(const std::vector<cv::Point>& contour);
int paddRoi(cv::Mat& image, cv::Rect& roi, cv::Rect& newroi, float paddval);
void computeScharrX(const cv::Mat &input, cv::Mat &output);

void computeScharrY(const cv::Mat &input, cv::Mat &output);

int paddRoiLimit(cv::Mat& image, cv::Rect& roi, cv::Rect& newroi, float paddval);
int roiDetect(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi);
int calImageThread(cv::Mat& img, int DownSamplingRatio);

double calculateMean_small(cv::Mat image);
void computeSobelX(const cv::Mat &input, cv::Mat &output);
void computeSobelY(const cv::Mat &input, cv::Mat &output);
void markConnectedPoints(cv::Mat& image, cv::Mat& maskimg, cv::Point seedPoint, int threshold);
void TopHat(cv::Mat& image, cv::Mat& outImage);
cv::Point2i find_contour(std::vector<cv::KeyPoint> &keypoints, cv::Mat &cutimg, cv::Rect opnenroi, cv::Rect prerect, cv::Mat &pre_img);
void blackTopHat(cv::Mat& image, cv::Mat& outImage);
void blackHat(cv::Mat& image, cv::Mat& outImage);

int matchTemp(cv::Mat& img, cv::Mat& temp, cv::Point& pt1, cv::Point& pt2);
int matchTemp(cv::Mat& img, cv::Mat& temp,cv::Mat& gradeIm, cv::Point& pt1, cv::Point& pt2);
bool isPointInRect(cv::Point pt, cv::Rect rect);
bool isRectInRect(const cv::Rect& innerRect, const cv::Rect& outerRect, int margin);
int unionArea(const cv::Rect& rect1, const cv::Rect& rect2);
double computeIoU(const cv::Rect& rect1, const cv::Rect& rect2);
bool isPointInsideContours(const cv::Point& pt, const std::vector<std::vector<cv::Point>>& contours);