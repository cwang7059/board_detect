/******************************************************************************

  Copyright (C), 2024, FineTrack

 ******************************************************************************
  File Name     : FTDetector.h
  Version       : V2.1.1
  Author        : wangtao
  Created       : 2024
  Description   :
******************************************************************************/
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <math.h>
#include <Eigen/Dense>
#include <vector>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <dirent.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <fstream>
#include <sstream>
#include <omp.h>
#include "ftins_nnie_interface.h"
#include "ftTensor.h"
#include "ftutil.h"
#include <opencv2/opencv.hpp>
#include "opencv2/highgui.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/core.hpp"
#include "opencv2/dnn.hpp"

typedef struct detect_result
{
	int classId;
	float confidence;
	cv::Rect_<float> box;
} detect_result;

class FTDetector
{
public:
	static bool isOverlapping(const cv::Rect &r1, const cv::Rect &r2)
	{
		return (r1.x < r2.x + r2.width && r1.x + r1.width > r2.x &&
				r1.y < r2.y + r2.height && r1.y + r1.height > r2.y);
	}

	/// @brief FTDetector ini,load hyper params.
	/// @param FTerror: if return 0, ini successful, else error.
	/// @return
	FTDetector(int &FTerror);

	~FTDetector();

	/// @brief detect used HISI platform.
	/// @param inferimg
	/// @param results
	/// @return if return 0, infer successful, else error.
	int FTinfer(cv::Mat &inferimg, std::vector<detect_result> &results);

	/// @brief Merged and filtered AI_det results and tradition_det results.
	/// @param dl_results: AI_det results
	/// @param tr_results: tradition_det results
	/// @return if return 0, infer successful, else error.
	int filterresult(std::vector<detect_result> &dl_results, std::vector<cv::Rect> &tr_results);

	std::vector<std::vector<cv::Size2f>> anchors =
		{{{116, 90}, {156, 198}, {373, 326}},
		 {{30, 61}, {62, 45}, {59, 119}}};
	float conf_threshold = 0.5;
	float nms_threshold = 0.3;
	int Infererror = 0;
	int img_width = 640;
	int img_height = 512;
	int num_classes = 5;
	char *model_path;
	bool debug = false; // debug mode: print alg info, incluling the pic.

private:
	NNIE *ft_det_;
};