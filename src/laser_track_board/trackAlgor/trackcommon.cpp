//#include "common.h"
#include "recttools.hpp"
#include <thread>
cv::Mat CV_32F2CV_8(cv::Mat& image) {
	cv::Mat dst;
	//double minVal = 0;
	//double maxVal = 255;

	image.convertTo(dst, CV_8U);
	return dst;

}
int myOtsu(cv::Mat & src) {
	// 1.直方图计算：首先计算图像的灰度直方图，得到每个灰度级的像素数量。 	
	// 2.累加概率：计算每个灰度级及其以下灰度级的像素数量的累积概率。
	// 3.前景和背景均值：对于每个可能的阈值，计算前景和背景的均值。
	// 4.类间方差计算：使用前景和背景的均值和累加概率，计算类间方差。
	// 5.最优阈值选择：选择使得类间方差最大的阈值作为分割阈值。
	const int GrayScale = 256;
	int pixCount[GrayScale] = { 0 };
	int pixSum = src.cols * src.rows;
	float pixPro[GrayScale] = { 0 };
	float w0, w1, u0tmp, u1tmp, u0, u1, deltaTmp, deltaMax = 0;
	int th=0;

	// 1.直方图计算
	// 统计每个灰度中像素的个数
	for (int i = 0; i < src.cols; i++) {
		for (int j = 0; j < src.rows; j++) {
			pixCount[src.at<uchar>(j, i)]++;
		}
	}

	// 计算每个灰度级的像素数目占整个图像的比例
	for (int i = 0; i < GrayScale; i++) {
		pixPro[i] = pixCount[i] * 1.0 / pixSum;
	}

	// 遍历所有的个下高速阈值条件，检测哪一个类间方差最大
	for (int i = 0; i < GrayScale; i++) {
		w0 = w1 = u0tmp = u1tmp = u0 = u1 = deltaTmp = 0;
		for (int j = 0; j < GrayScale; j++) {
			// 背景
			if (j < i) {
				w0 += pixPro[j]; //累积背景类别的权重
				u0tmp += j * pixPro[j];//加权和
			}
			else {// 前景
				w1 += pixPro[j];
				u1tmp += j * pixPro[j];

			}
		}

		u0 = u0tmp / w0;// 背景均值
		u1 = u1tmp / w1;//前景均值
		// 求类间方差g = w1 * w2 * (u1 - u2) ^ 2
		deltaTmp = (float)(w0*w1*pow((u0 - u1), 2));
		//判断最大的类间方差
		if (deltaTmp > deltaMax)
		{
			deltaMax = deltaTmp;
			th = i;
		}
	}

	return th;
}

int myOtsu(cv::Mat & src, int lowVal, int highVal) {
	// 1.直方图计算：首先计算图像的灰度直方图，得到每个灰度级的像素数量。
	// 2.累加概率：计算每个灰度级及其以下灰度级的像素数量的累积概率。
	// 3.前景和背景均值：对于每个可能的阈值，计算前景和背景的均值。
	// 4.类间方差计算：使用前景和背景的均值和累加概率，计算类间方差。
	// 5.最优阈值选择：选择使得类间方差最大的阈值作为分割阈值。
	const int GrayScale = 256;
	int pixCount[GrayScale] = { 0 };
	int pixSum = 0;
	float pixPro[GrayScale] = { 0 };
	float w0, w1, u0tmp, u1tmp, u0, u1, deltaTmp, deltaMax = 0;
	int th = 0;

	// 1.直方图计算
	// 统计每个灰度中像素的个数
	for (int i = 0; i < src.cols; i++) {
		for (int j = 0; j < src.rows; j++) {
			// 在一定范围内算入
			uchar pixVal = src.at<uchar>(j, i);
			if (pixVal > lowVal  && pixVal < highVal) {
				pixCount[pixVal]++;
				pixSum++;
			}

		}
	}

	// 计算每个灰度级的像素数目占整个图像的比例
	for (int i = lowVal; i < highVal; i++) {
		pixPro[i] = pixCount[i] * 1.0 / pixSum;
	}

	// 遍历所有的个下高速阈值条件，检测哪一个类间方差最大
	for (int i = lowVal; i < highVal; i++) {
		w0 = w1 = u0tmp = u1tmp = u0 = u1 = deltaTmp = 0;
		for (int j = lowVal; j < highVal; j++) {
			// 背景
			if (j < i) {
				w0 += pixPro[j]; //累积背景类别的权重
				u0tmp += j * pixPro[j];//加权和
			}
			else {// 前景
				w1 += pixPro[j];
				u1tmp += j * pixPro[j];

			}
		}

		u0 = u0tmp / w0;// 背景均值
		u1 = u1tmp / w1;//前景均值
		// 求类间方差g = w1 * w2 * (u1 - u2) ^ 2
		deltaTmp = (float)(w0*w1*pow((u0 - u1), 2));
		//判断最大的类间方差
		if (deltaTmp > deltaMax)
		{
			deltaMax = deltaTmp;
			th = i;
		}
	}

	return th;
}
void HistShow(cv::Mat& grayImage) {
	// 计算直方图
	int histSize[] = { 256 };
	float range[] = { 0, 256 };
	const float* histRange = { range };
	cv::Mat hist;
	bool uniform = true;
	bool accumulate = false;
	cv::calcHist(&grayImage, 1, 0, cv::Mat(), hist, 1, histSize, &histRange, uniform, accumulate);

	// 归一化直方图
	cv::normalize(hist, hist, 0, 255, cv::NORM_MINMAX, -1, cv::Mat());

	// 创建一个用于显示直方图的窗口
	int hist_w = 512; int hist_h = 400;
	int bin_w = cvRound((double)hist_w / histSize[0]);

	cv::Mat histImage(hist_h, hist_w, CV_8UC3, cv::Scalar(0, 0, 0));

	// 绘制直方图
	for (int i = 1; i < histSize[0]; i++) {
		////std::cout << "hist::" << hist.at<float>(i) << std::endl;
		cv::line(histImage, cv::Point(bin_w * (i - 1), hist_h - cvRound(hist.at<float>(i - 1) * histImage.rows / 255.0)),
			cv::Point(bin_w * (i), hist_h - cvRound(hist.at<float>(i) * histImage.rows / 255.0)),
			cv::Scalar(255, 0, 0), 2, 8, 0);
	}




	// 找到直方图中的谷底作为阈值
	int threshold = 0;
	double minCovariation = DBL_MAX;
	for (int i = 1; i < 256; i++) {
		double covariation = 0;
		for (int j = 0; j < 256; j++) {
			covariation += (j - i) * hist.at<float>(j);
		}
		covariation /= 255 - i;
		if (covariation < minCovariation) {
			minCovariation = covariation;
			threshold = i;
		}
	}
	////std::cout << "threshold::" << threshold << std::endl;

	// 创建二值化图像
	cv::Mat binaryImage;
	cv::threshold(grayImage, binaryImage, threshold, 255, cv::THRESH_BINARY);

	// 显示直方图
	//cv::imshow("Histogram", histImage);
	//cv::imshow("binaryImage", binaryImage);
	//cv::waitKey(0);
}


cv::Mat medianBlur(cv::Mat& image, int ksize) {

	cv::Mat outputImage;
	cv::medianBlur(image, outputImage, ksize);
	return outputImage;
}
int Hist(cv::Mat& image, cv::Mat& outImg) {
	// 计算直方图
	int histSize[] = { 256 };
	float range[] = { 0, 256 };
	const float* histRange = { range };

	bool uniform = true;
	bool accumulate = false;
	cv::calcHist(&image, 1, 0, cv::Mat(), outImg, 1, histSize, &histRange, uniform, accumulate);
	//cv::imshow("outImg", outImg);
	// 归一化直方图
	cv::normalize(outImg, outImg, 0, 255, cv::NORM_MINMAX, -1, cv::Mat());
	//cv::imshow("normalizeoutImg", outImg);
	//cv::waitKey(0);
	return 0;
}
int judgeScene(cv::Mat& img) {
	return 0;
}

double evaluateShape(const std::vector<cv::Point>& contour) {
	double perimeter = cv::arcLength(contour, true);
	cv::Point2f center;
	float radius;
	cv::minEnclosingCircle(contour, center, radius); // 忽略返回值，使用perimeter和radius计算圆形度

	double roundness = (perimeter * perimeter) / (4 * CV_PI * CV_PI * radius * radius);
	return roundness;
}

int paddRoi(cv::Mat& image, cv::Rect roi, cv::Rect& newroi, float paddval) {
	// 对框继续padd  限制在图片内部
	int cx = roi.x + int(roi.width / 2.0);
	int cy = roi.y + int(roi.height / 2.0);
	newroi.width = roi.width * paddval;
	newroi.height = roi.height * paddval;
	newroi.x = cx - int(newroi.width / 2.0);
	newroi.y = cy - int(newroi.height / 2.0);
	double bottomRX = newroi.x + newroi.width;
	double bottemRY = newroi.y + newroi.height;

	if (newroi.x < 0)newroi.x = 1;
	if (newroi.y < 0)newroi.y = 1;
	if (bottomRX > image.cols)newroi.width = image.cols - (newroi.x + 1);
	if (bottemRY > image.rows)newroi.height = image.rows - (newroi.y + 1);
	if (newroi.width < 1 || newroi.height < 1 || newroi.width>image.cols || newroi.height>image.rows) {
		return -1;
	}

	return 0;
}

void computeScharrX( cv::Mat &input, cv::Mat &output)
{
	cv::Mat scharrx;
	cv::Scharr(input, scharrx, CV_64F, 1, 0);
	cv::convertScaleAbs(scharrx, output);
}
void computeScharrY( cv::Mat &input, cv::Mat &output)
{
	cv::Mat scharry;
	cv::Scharr(input, scharry, CV_64F, 0, 1);
	cv::convertScaleAbs(scharry, output);
}

void computeSobelX(const cv::Mat &input, cv::Mat &output)
{
	cv::Mat sobelx;
	cv::Sobel(input, sobelx, CV_64F, 1, 0);
	cv::convertScaleAbs(sobelx, output);
}
void computeSobelY(const cv::Mat &input, cv::Mat &output)
{
	cv::Mat sobely;
	cv::Sobel(input, sobely, CV_64F, 0, 1);
	cv::convertScaleAbs(sobely, output);
}
int paddRoiLimit(cv::Mat& image, cv::Rect& roi, cv::Rect& newroi, float paddval) {
	////std::cout << "roi::" << roi << std::endl;
	// 对框继续padd  限制在图片内部
	int cx = roi.x + int(roi.width / 2.0);
	int cy = roi.y + int(roi.height / 2.0);
	newroi.width = roi.width * paddval;
	newroi.height = roi.height * paddval;
	newroi.x = cx - int(newroi.width / 2.0);
	newroi.y = cy - int(newroi.height / 2.0);
	double bottomRX = newroi.x + newroi.width;
	double bottemRY = newroi.y + newroi.height;

	if (newroi.x < 0)newroi.x = 1;
	if (newroi.y < 0)newroi.y = 1;
	if (bottomRX > image.cols)newroi.width = image.cols - (newroi.x + 1);
	if (bottemRY > image.rows)newroi.height = image.rows - (newroi.y + 1);
	////std::cout << "newroi::" << newroi << std::endl;
	//if (newroi.width < 1 || newroi.height < 1 || newroi.width>image.cols || newroi.height>image.rows || bottomRX<0) {
	if (newroi.width < 1 || newroi.height < 1 || bottomRX<0 || bottemRY<0 || newroi.x> image.cols || newroi.y> image.rows) {
		////std::cout << "...newroi.width < 1 || newroi.height < 1 || newroi.width>image.cols || newroi.height>image.rows... -1" << std::endl;
		return -1;
	}

	return 0;
}

int paddRoi(cv::Mat& image, cv::Rect& roi, cv::Rect& newroi, float paddval) {
	// 对框继续padd  限制在图片内部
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
	if (newroi.width < 1 || newroi.height < 1 || newroi.width>image.cols || newroi.height>image.rows) {
		return -1;
	}

	return 0;
}


int roiDetect(cv::Mat& image, cv::Rect& roi, cv::Rect& outroi) {
	cv::Rect newroi;
	int Res;
	Res = paddRoiLimit(image, roi, newroi, 2); //在这里限制过一次框了 确定框在图内部
	if (Res == -1) {
		////std::cout << "....paddRoiLimit -1...." << std::endl;
		return -1;
	}
	// 如果框不在图中 退出

	// 在求出当前点击的中心点 在新坐标抠图的相对位置
	cv::Point new_rc;
	new_rc.x = roi.x - newroi.x;
	new_rc.y = roi.y - newroi.y;
	////std::cout << "new_rc::" << new_rc << std::endl;
	////std::cout << "newroi::" << newroi << std::endl;
	// 梯度求导得到疑似目标的位置

	cv::Rect boundingRect;
	std::vector<cv::Rect> boundingRects;
	cv::Mat cimg = image.clone();
	cv::Mat scharrx, scharry, edge_Scharr, MORPH_CLOSE;

	if (newroi.width < 1 || newroi.height < 1 || newroi.width>cimg.cols || newroi.height>cimg.rows) {
		////std::cout << "...newroi.width < 1 || newroi.height < 1 || newroi.width>cimg.cols || newroi.height>cimg.rows... -1" << std::endl;
		return -1;
	}
	cv::Mat roiimg = cimg(newroi);

	std::thread threadX(computeScharrX, std::ref(roiimg), std::ref(scharrx));
	std::thread threadY(computeScharrY, std::ref(roiimg), std::ref(scharry));
	threadX.join();
	threadY.join();
	edge_Scharr = scharrx + scharry;

	cv::threshold(edge_Scharr, MORPH_CLOSE, 200, 255, cv::THRESH_BINARY);
	cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	cv::dilate(MORPH_CLOSE, MORPH_CLOSE, kernel1);
	//cv::imshow("MORPH_CLOSE", MORPH_CLOSE);
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	cv::findContours(MORPH_CLOSE, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

	////std::cout << "contours::" << contours.size() << std::endl;
	//cv::drawContours(roiimg, contours, -1, 255);
	if (!contours.empty()) {

		for (const auto& cont : contours) {
			double area = cv::contourArea(cont);
			if (area > 2) {
				boundingRect = cv::boundingRect(cont);
				boundingRects.push_back(boundingRect);
				//////std::cout << "boundingRect::" << boundingRect << std::endl;
				//cv::rectangle(roiimg, boundingRect, cv::Scalar(255, 0, 0), 1);

			}
		}
	}
	else {
		////std::cout << "...contours.empty()... -1" << std::endl;
		return -1;

	}

	if (boundingRects.empty()) {
		////std::cout << "...boundingRects.empty()... -1" << std::endl;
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
	
	//cv::rectangle(image, outroi, (0, 0, 255), 1);
	//cv::imshow("ima", image);
	//cv::waitKey(1000000);

	return 0;
}

double calculateMean_small(cv::Mat image) {
	int width = image.rows;
	int height = image.cols;
	int total = width * height;
	double sum = 0.0;
	int pnum = 0;
	for (int i = 0; i < image.rows; i++) {
		for (int j = 0; j < image.cols; j++) {
			int pval = image.at<uchar>(i, j);
			if (pval > 10) {
				sum += pval;
				pnum += 1;
			}

		}
	}
	return int(sum / pnum);
}

int calImageThread(cv::Mat& img, int DownSamplingRatio) {
	int cols = img.cols / DownSamplingRatio; //宽
	int rows = img.rows / DownSamplingRatio; // 高

	cv::Mat imgR;
	cv::resize(img, imgR, cv::Size(cols, rows));

	int thrLowS = calculateMean_small(imgR);
	float calLowThreadPixThread = 20;
	int thrLowO = myOtsu(imgR, (int)calLowThreadPixThread, 256);
	int thrLast = int((thrLowS + thrLowO) / 2);
	int diffval = std::abs(thrLowS - thrLowO);
	////std::cout << "thrLowO::" << thrLowO << "  thrLowS::" << thrLowS << std::endl;
	return thrLast;
}


void markConnectedPoints(cv::Mat& image, cv::Mat& maskimg, cv::Point seedPoint, int threshold) {
	if (image.empty() || image.channels() != 1) {
		std::cerr << "Invalid image" << std::endl;
		return;
	}

	auto start_time = std::chrono::high_resolution_clock::now();
	int height = image.rows;
	int width = image.cols;
	std::vector<bool> visited(height * width, false);
	std::deque<cv::Point> queue;

	// 确保种子点在图像范围内
	if (seedPoint.x < 0 || seedPoint.x >= width || seedPoint.y < 0 || seedPoint.y >= height) {
		std::cerr << "Seed point is out of image bounds" << std::endl;
		return;
	}

	queue.push_back(seedPoint);
	visited[seedPoint.y * width + seedPoint.x] = true;

	// 在循环外部初始化种子点像素值
	uchar seedPixel = image.at<uchar>(seedPoint);

	auto setPixelAt = [&maskimg](cv::Point pt, uchar value) { maskimg.at<uchar>(pt) = value; };
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
	////std::cout << "use tine:::::" << duration.count() << " us" << std::endl;
	while (!queue.empty()) {
		cv::Point currentPoint = queue.front();
		queue.pop_front();

		// 在循环内部获取当前点的像素值
		uchar currentPixel = image.at<uchar>(currentPoint);

		// 计算差异
		int diff = abs(currentPixel - seedPixel);


		if (diff < threshold) {
			setPixelAt(currentPoint, 255);

			//int directions[8][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {-1, 1}, {1, -1}, {1, 1} };
			int directions[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
			for (auto& dir : directions) {
				int neighborX = currentPoint.x + dir[0];
				int neighborY = currentPoint.y + dir[1];
				if (neighborX >= 0 && neighborX < width && neighborY >= 0 && neighborY < height) {
					//
					cv::Point neighbor(neighborX, neighborY);
					//auto end_time = std::chrono::high_resolution_clock::now();
					//auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
					//////std::cout << "use tine:::::" << duration.count() << " us" << std::endl;


					int indexNeighbor = neighborY * width + neighborX;
					if (!visited[indexNeighbor]) {
						queue.push_back(neighbor);
						visited[indexNeighbor] = true;
					}
				}
			}
		}
	}


	auto last = std::chrono::high_resolution_clock::now();
	auto duration2 = std::chrono::duration_cast<std::chrono::microseconds>(last - end_time);
	////std::cout << "use tine:::::" << duration2.count() << " us" << std::endl;


}

//较大的sigmaSpace值会使滤波器对边缘更加敏感，从而更好地保持边缘清晰。60-120
//较大的sigmaColor值允许更广泛的颜色差异，从而保留更多的细节，但也可能导致更多的噪声保留。较小的sigmaColor值将减少噪声，但可能会模糊图像的边缘和细节  10-50
cv::Mat bilateralFilter(cv::Mat& inputImage, int d, double sigmaColor, double sigmaSpace, int borderType) {
	cv::Mat outputImage;
	cv::bilateralFilter(inputImage, outputImage, d, sigmaColor, sigmaSpace, borderType);
	return outputImage;
}
double contourDistance(const std::vector<cv::Point>& contour1, const std::vector<cv::Point>& contour2) {
	// Compute the minimum distance between contour1 and contour2
	double minDistance = DBL_MAX;
	for (const auto& point1 : contour1) {
		for (const auto& point2 : contour2) {
			double distance = cv::norm(point1 - point2);
			if (distance < minDistance) {
				minDistance = distance;
			}
		}
	}
	return minDistance;
}
template <typename T>
double median(std::vector<T>& values) {
	size_t size = values.size();
	if (size == 0) {
		// Handle empty vector
		return 0.0;
	}

	std::sort(values.begin(), values.end());

	if (size % 2 == 0) {
		// If the size is even, average the two middle values
		return (values[size / 2 - 1] + values[size / 2]) / 2.0;
	}
	else {
		// If the size is odd, take the middle value
		return static_cast<double>(values[size / 2]);
	}
}

void TopHat(cv::Mat& image, cv::Mat& outImage) {
	cv::Mat erodeImage, kernel, subtractImage;
	kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));

	cv::erode(image, erodeImage, kernel);
	cv::subtract(image, erodeImage, subtractImage);
	outImage = erodeImage;
	//cv::threshold(subtractImage, outImage, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
}

void blackHat(cv::Mat& image, cv::Mat& outImage) {
	cv::Mat dilateImage, kernel, subtractImage;
	kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));

	cv::dilate(image, dilateImage, kernel);
	cv::subtract(dilateImage, image, subtractImage);
	cv::threshold(subtractImage, outImage, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
}

void blackTopHat(cv::Mat& image, cv::Mat& outImage) {
	cv::Mat erodeImage, dilateImage, kernel, subtractImageE, subtractImageD, addImage;
	cv::Point maxLoc;
	kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));

	cv::erode(image, erodeImage, kernel);
	cv::subtract(image, erodeImage, subtractImageE);

	cv::dilate(image, dilateImage, kernel);
	cv::subtract(dilateImage, image, subtractImageD);
	outImage = subtractImageE + subtractImageD;

	//cv::threshold(addImage, outImage, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

}
//void Sobel(cv::Mat )

cv::Point2i find_contour(std::vector<cv::KeyPoint> &keypoints, cv::Mat &cutimg, cv::Rect opnenroi, cv::Rect prerect, cv::Mat &pre_img) {
	int lxc = 0;
	int lyc = 0;
	int x = prerect.x;
	int y = prerect.y;
	int w = prerect.width;
	int h = prerect.height;
	int xc = x + w / 2;
	int yc = y + h / 2;
	int x1 = opnenroi.x;
	int y1 = opnenroi.y;
	int x2 = opnenroi.x + opnenroi.width;
	int y2 = opnenroi.y + opnenroi.height;

	int threshold = static_cast<int>(std::max_element(keypoints.begin(), keypoints.end(),
		[](const cv::KeyPoint &a, const cv::KeyPoint &b) {
		return a.response < b.response; })->response);

	int lower_threshold = static_cast<int>(threshold * 0.8);
	int upper_threshold = static_cast<int>(threshold * 1.2);

	cv::Mat scimg;
	cv::Canny(cutimg, scimg, lower_threshold, upper_threshold);
	//cv::imshow("scimg", scimg);
	//cv::waitKey(10);

	std::vector<std::vector<cv::Point>> contours;
	cv::findContours(scimg, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

	int mindist = 10000;

	// Calculate correlate pre with current
	int x22 = x + w;
	int y22 = y + h;
	cv::Mat pre_img_copy = pre_img.clone();
	cv::Mat cut_preimg = pre_img(cv::Rect(x, y, w, h));
	std::vector<int> distances;

	for (const auto &contour : contours) {
		cv::Rect bounding_rect = cv::boundingRect(contour);
		int xx = bounding_rect.x;
		int yy = bounding_rect.y;
		int ww = bounding_rect.width;
		int hh = bounding_rect.height;
		int xx_centr = xx + ww / 2 + x1;
		int yy_centr = yy + hh / 2 + y1;
		int dist1 = std::abs(xx_centr - xc) + std::abs(yy_centr - yc);

		if (dist1 > 15) {
			////std::cout << "......distance is to long  >15 ......" << std::endl;
			continue;
		}

		int area1 = w * h;
		int area2 = ww * hh;
		int dist2 = std::abs(ww * hh - w * h);
		double val = static_cast<double>(dist2) / area1;

		if (val > 1.5) {
			////std::cout << "......distance is to long  > 1.5 ......" << std::endl;
			continue;
		}

		int dist = static_cast<int>(0.3 * dist1 + 0.7 * dist2);
		distances.push_back(dist);

		if (dist < mindist) {
			mindist = dist;
			lxc = xx_centr;
			lyc = yy_centr;
		}
	}

	////std::cout << "distances: ";
	for (int dist : distances) {
		////std::cout << dist << " ";
	}
	////std::cout << std::endl;
	////std::cout << "mindist: " << mindist << std::endl;
	return cv::Point2i(lxc, lyc);
}


// 判断是否在图中
bool isPointInRect(cv::Point pt, cv::Rect rect) {
	return pt.x >= rect.x&&pt.x <= rect.x + rect.width&&
		pt.y >= rect.y&& pt.y <= rect.y + rect.height;
}
// 计算两点之间的角度
float calculateAngle(const cv::Point2f& pt1, const cv::Point2f& pt2) {
	float dx = pt2.x - pt1.x;
	float dy = pt2.y - pt1.y;
	return atan2(dy, dx);
}



// 计算两个矩形的交集
cv::Rect intersectRect(const cv::Rect& rect1, const cv::Rect& rect2) {
	int x1 = std::max(rect1.x, rect2.x);
	int y1 = std::max(rect1.y, rect2.y);
	int x2 = std::min(rect1.x + rect1.width, rect2.x + rect2.width);
	int y2 = std::min(rect1.y + rect1.height, rect2.y + rect2.height);

	int width = std::max(0, x2 - x1);
	int height = std::max(0, y2 - y1);

	return cv::Rect(x1, y1, width, height);
}

// 计算两个矩形的并集
int unionArea(const cv::Rect& rect1, const cv::Rect& rect2) {
	int area1 = rect1.width * rect1.height;
	int area2 = rect2.width * rect2.height;
	int intersectionArea = intersectRect(rect1, rect2).area();

	return area1 + area2 - intersectionArea;
}

// 计算交并比 IoU
double computeIoU(const cv::Rect& rect1, const cv::Rect& rect2) {
	cv::Rect intersection = intersectRect(rect1, rect2);
	int intersectionArea = intersection.area();
	int uArea = unionArea(rect1, rect2);

	if (uArea == 0) {
		return 0.0; // 避免除以0的情况
	}

	return static_cast<double>(intersectionArea) / uArea;
}


bool isRectInRect(const cv::Rect& innerRect, const cv::Rect& outerRect, int margin) {
	// 检查 innerRect 的左上角是否在 outerRect 内
	bool isTopLeftInside = innerRect.x >= outerRect.x - margin &&
		innerRect.y >= outerRect.y - margin;

	// 检查 innerRect 的右下角是否在 outerRect 内
	bool isBottomRightInside = innerRect.x + innerRect.width <= outerRect.x + outerRect.width+ margin &&
		innerRect.y + innerRect.height <= outerRect.y + outerRect.height + margin;

	return isTopLeftInside && isBottomRightInside;
}


int matchTemp(cv::Mat& img, cv::Mat& temp, cv::Point& pt1, cv::Point& pt2, double& matchVal) {

	cv::Mat scharrx, scharry, edge_Scharr, binImg, closeimg, cuttemp, blackpart, dilateBlackpart, lastbinImg, obimg, obmask;
	computeSobelX(temp, scharrx);
	computeSobelY(temp, scharry);
	cv::addWeighted(scharrx, 0.5, scharry, 0.5, 0, edge_Scharr);
	cv::threshold(edge_Scharr, binImg, 15, 255, cv::THRESH_BINARY);
	cv::threshold(temp, blackpart, 220, 255, cv::THRESH_BINARY);

	cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	//cv::morphologyEx(binImg, closeimg, cv::MORPH_CLOSE, kernel1);
	cv::dilate(binImg, closeimg, kernel1);
	cv::Mat kernel2 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
	cv::dilate(blackpart, dilateBlackpart, kernel2);
	// 把255值变成1
	cv::Mat binDilateBlackpart = dilateBlackpart.clone();
	binDilateBlackpart.setTo(1, dilateBlackpart == 0);
	binDilateBlackpart.setTo(0, binDilateBlackpart == 255);

	float sumBinImg = cv::sum(binDilateBlackpart)[0];
	float sumAll = binDilateBlackpart.cols*binDilateBlackpart.rows;
	float scaleImg = sumBinImg / sumAll;
	if (scaleImg < 0.2) {
		//std::cout << "...........light scale >0.8.................." << std::endl;
		return -1;
	}



	cv::multiply(closeimg, binDilateBlackpart, lastbinImg);;

	std::vector<std::vector<cv::Point>> contours, contours2;
	cv::findContours(lastbinImg, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	if (contours.empty()) {
		//std::cout << " .......... match contours.empty ..........." << std::endl;
		return -1;
	}
	// 2. 找出其中最大的轮廓
	std::vector<cv::Point> largestContour, largestContour2;
	double maxArea = 0.0;

	for (const auto& contour : contours) {
		double area = cv::contourArea(contour);
		if (area > maxArea) {
			maxArea = area;
			largestContour = contour;
		}
	}
	if (largestContour.empty()) {
		//std::cout << " .......... match largestContour.empty ..........." << std::endl;
		return -1;
	}

	//3. 获取外接矩形
	cv::Rect boundingRect = cv::boundingRect(largestContour);

	try
	{
		obimg = temp(boundingRect);
		obmask = lastbinImg(boundingRect);
	}
	catch (const std::exception&)
	{
		return -1;
	}
	// 判断尺寸
	if (obimg.rows > img.rows || obimg.cols > img.cols || obimg.cols<=0 || obimg.rows<=0) {
		//std::cout << " .......... obimg.rows > img.rows || obimg.cols > img.cols ..........." << std::endl;
		return -1;
	}
	// 4. 匹配
	cv::Mat result;
	try
	{
		cv::matchTemplate(img, obimg, result, cv::TM_CCORR_NORMED, obmask);// TM_CCORR相关性 TM_CCORR_NORMED归一化相关性匹配  TM_SQDIFF
	}
	catch(const std::exception& e)
	{
		//std::cout << ".................. match error ................." << std::endl;
		return -1;
	}
	
	
	double minVal, maxVal;
	cv::Point minLoc, maxLoc, matchLoc;
	minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc, cv::Mat());
	matchVal = maxVal;
	// 最佳匹配位置
	matchLoc = maxLoc;
	////std::cout << "Best match top-left position: " << matchLoc << std::endl;
	////std::cout << "Best match value: " << maxVal << std::endl;

	// 映射回原图
	pt1 = matchLoc;
	pt2.x = boundingRect.x;
	pt2.y = boundingRect.y;

	//cv::circle(img, pt1, 3, cv::Scalar(0, 0, 255), -1);
	//cv::circle(temp, pt2, 3, cv::Scalar(0, 0, 255), -1);
	//cv::imshow("img", img);
	//cv::imshow("temp", temp);
	//cv::waitKey(10);

	return 0;
}

int matchTemp(cv::Mat& img, cv::Mat& temp, cv::Mat& gradeIm, cv::Point& pt1, cv::Point& pt2) {
	cv::Mat scharrx, scharry, edge_Scharr, binImg, closeimg, cuttemp, blackpart, dilateBlackpart, lastbinImg, obimg, obmask;
	//computeSobelX(temp, scharrx);
	//computeSobelY(temp, scharry);
	//cv::addWeighted(scharrx, 0.5, scharry, 0.5, 0, edge_Scharr);

	//cv::threshold(edge_Scharr, binImg, 25, 255, cv::THRESH_BINARY);

	cv::threshold(temp, blackpart, 220, 255, cv::THRESH_BINARY);

	cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	//cv::morphologyEx(binImg, closeimg, cv::MORPH_CLOSE, kernel1);
	cv::dilate(gradeIm, closeimg, kernel1);
	cv::Mat kernel2 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
	cv::dilate(blackpart, dilateBlackpart, kernel2);
	// 把255值变成1
	cv::Mat binDilateBlackpart = dilateBlackpart.clone();
	binDilateBlackpart.setTo(1, dilateBlackpart == 0);
	binDilateBlackpart.setTo(0, binDilateBlackpart == 255);
	float sumBinImg = cv::sum(binDilateBlackpart)[0];
	float sumAll = binDilateBlackpart.cols*binDilateBlackpart.rows;
	float scaleImg = sumBinImg / sumAll;
	if (scaleImg < 0.2) {
		//std::cout << "...........light scale >0.8.................." << std::endl;
		return -1;
	}

	cv::multiply(closeimg, binDilateBlackpart, lastbinImg);;

	std::vector<std::vector<cv::Point>> contours, contours2;
	cv::findContours(lastbinImg, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	// 2. 找出其中最大的轮廓
	std::vector<cv::Point> largestContour, largestContour2;
	double maxArea = 0.0;

	for (const auto& contour : contours) {
		double area = cv::contourArea(contour);
		if (area > maxArea) {
			maxArea = area;
			largestContour = contour;
		}
	}

	//3. 获取外接矩形
	cv::Rect boundingRect = cv::boundingRect(largestContour);

	try
	{

		obimg = temp(boundingRect);
		obmask = lastbinImg(boundingRect);
	}
	catch (const std::exception&)
	{

		return -1;
	}

	// 4. 匹配
	cv::Mat result;
	try
	{
		cv::matchTemplate(img, obimg, result, cv::TM_CCORR_NORMED, obmask);// TM_CCORR相关性 TM_CCORR_NORMED归一化相关性匹配  TM_SQDIFF
	}	catch (const std::exception&)
	{
		//std::cout<<"............................catch matchTemplate.........................."<<std::endl;
		return -1;
	}
	

	double minVal, maxVal;
	cv::Point minLoc, maxLoc, matchLoc;
	minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc, cv::Mat());

	// 最佳匹配位置
	matchLoc = maxLoc;
	////std::cout << "Best match top-left position: " << matchLoc << std::endl;
	////std::cout << "Best match value: " << maxVal << std::endl;

	// 映射回原图
	pt1 = matchLoc;
	pt2.x = boundingRect.x;
	pt2.y = boundingRect.y;

	return 0;
}
int UseMonCentJiustRect(std::vector<cv::Point>& contour, cv::Rect& initRect, cv::Rect& outRect, int& cvl, int thresholdVal) {
	cv::Rect crect = cv::boundingRect(contour);

	cv::Moments M = cv::moments(contour);
	int mcx = static_cast<int>(M.m10 / M.m00);
	int mcy = static_cast<int>(M.m01 / M.m00);

	int x1 = crect.x;
	int y1 = crect.y;
	int x2 = crect.x + crect.width;
	int y2 = crect.y + crect.height;

	int minw = 0, minh = 0;
	int fxx = -1;
	int fxy = -1;
	int disx1 = std::abs(x1 - mcx);
	int disx2 = std::abs(x2 - mcx);

	int disy1 = std::abs(y1 - mcy);
	int disy2 = std::abs(y2 - mcy);

	int xcVal = std::abs(disx1 - disx2);
	int ycVal = std::abs(disy1 - disy2);

	
	if (xcVal > ycVal) {
		cvl = xcVal;
	}
	else
	{
		cvl = ycVal;
	}

	if (disx1 < disx2) {
		minw = disx1;
		fxx = 0;
	}
	else
	{
		minw = disx2;
		fxx = 1;
	}
	if (disy1 < disy2) {
		minh = disy1;
		fxy = 0;
	}
	else
	{
		minh = disy2;
		fxy = 1;
	}
	//........... 如果x偏的太多  就调整框 .........//
	if (xcVal > thresholdVal) {
		// 判断在最短边在哪个方向？
		if (fxx == 0) {
			// 左边
			outRect.x = x1;
		}
		else {
			// 右边
			outRect.x = x2 - initRect.width;
			if (outRect.x < 0)outRect.x = 0;
		}
		outRect.width = initRect.width;
		
	}
	else
	{
		outRect.x = x1;
		outRect.width = crect.width;
	}

	/////....... 如果y偏的太多 就调整框 .........//////
	if (ycVal > thresholdVal) {
		if (fxy == 0) {
			outRect.y = y1;
		}
		else
		{
			outRect.y = y2 - initRect.height;
			if (outRect.y < 0)outRect.y = 0;
		}
		outRect.height = initRect.height;
	}
	else
	{
		outRect.y = y1;
		outRect.height = crect.height;
	}

	return 0;
}