#ifndef FTINS_NNIE_INTERFACE_H
#define FTINS_NNIE_INTERFACE_H

#include <stdio.h>
#include "ftTensor.h"
#include "ftsample_comm_nnie.h"
#include "opencv2/highgui.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/core.hpp"
#include "opencv2/dnn.hpp"
#define MAX_OUTPUT_NUM 5

class NNIE
{
public:
    NNIE();
    ~NNIE();

public:
    int init(const char *model_path, const int image_height = 416, const int image_width = 416);
    int run(const char *file_path);
    int run(cv::Mat& img);
    int run(const unsigned char *data);
    void finish();
    void change2bgr(cv::Mat& img, const char *outname);
    Tensor getOutputTensor(int index);

protected:
    const char *_file_path;
    const unsigned char *_data;
    const char *model_path_;
    int image_height_;
    int image_width_;
    Tensor output_tensors_[MAX_OUTPUT_NUM];

    SAMPLE_SVP_NNIE_MODEL_S s_stModel_ ;
    SAMPLE_SVP_NNIE_PARAM_S s_stNnieParam_ ;
    SAMPLE_SVP_NNIE_CFG_S   stNnieCfg_ ;
};

#endif