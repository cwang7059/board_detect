#include "FTDetector.h"

using namespace std;
using namespace cv;
using namespace Eigen;
using namespace std::chrono;

FTDetector::FTDetector(int &FTerror)
{
	FTerror = 0;
	// Load config.ini file
	std::ifstream configFile("FTDetector.ini");
	if (configFile.is_open())
	{
		//std::cout << "loading FTDetector.ini." << std::endl;
		std::string line;
		while (std::getline(configFile, line))
		{
			std::istringstream iss(line);
			std::string key, value;
			if (std::getline(iss, key, '=') && std::getline(iss, value))
			{
				//std::cout << "reading: " << key << "." << std::endl;
				if (key == "img_width")
				{
					try
					{
						img_width = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						FTerror = -1;
						std::cerr << "img_width 参数异常" << e.what() << '\n';
					}
				}
				else if (key == "img_height")
				{
					try
					{
						img_height = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						FTerror = -1;
						std::cerr << "img_height 参数异常" << e.what() << '\n';
					}
				}
				else if (key == "num_classes")
				{
					try
					{
						num_classes = std::stoi(value);
					}
					catch (const std::invalid_argument &e)
					{
						FTerror = -1;
						std::cerr << "num_classes 参数异常" << e.what() << '\n';
					}
				}
				else if (key == "conf_threshold")
				{
					try
					{
						conf_threshold = std::stod(value);
						if ((conf_threshold <= 0) || (conf_threshold > 1))
						{
							FTerror = -1;
							std::cerr << "conf_threshold 参数异常: it should be a double in (0, 1). " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						FTerror = -1;
						std::cerr << "conf_threshold 参数异常: it should be a double in (0, 1). " << '\n';
					}
				}
				else if (key == "nms_threshold")
				{
					try
					{
						nms_threshold = std::stod(value);
						if ((nms_threshold <= 0) || (nms_threshold > 1))
						{
							FTerror = -1;
							std::cerr << "nms_threshold 参数异常: it should be a double in (0, 1). " << '\n';
						}
					}
					catch (const std::invalid_argument &e)
					{
						FTerror = -1;
						std::cerr << "nms_threshold 参数异常: it should be a double in (0, 1). " << '\n';
					}
				}
				else if (key == "model_path")
				{
					model_path = (char *)malloc(value.length() + 1);
					if (model_path != nullptr)
					{
						std::strcpy(model_path, value.c_str());
					}
					else
					{
						FTerror = -1;
						std::cerr << "内存分配失败, 无法复制model_path参数\n";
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
						FTerror = -1;
						std::cerr << "debug 参数异常: it should be true or false. " << e.what() << '\n';
					}
				}
				else
				{
					FTerror = -1;
					//std::cout << "this parameter(" << key << ") is invalid " << std::endl;
				}
			}
		}
		configFile.close();
	}
	else
	{
		FTerror = -1;
		//std::cout << "Failed to open FTDetector.ini file." << std::endl;
	}

	ft_det_ = new NNIE();
	int init_error = ft_det_->init(model_path);

	if (init_error != 0)
	{
		FTerror = init_error;
	}

	if (debug)
	{
		//std::cout << "Init state is : " << FTerror << " (Return 0 for success; otherwise, indicate failure.)" << std::endl;
		//std::cout << "conf_threshold : " << conf_threshold << std::endl;
		//std::cout << "nms_threshold : " << nms_threshold << std::endl;
		//std::cout << "img_width : " << img_width << std::endl;
		//std::cout << "img_height : " << img_height << std::endl;
		//std::cout << "num_classes : " << num_classes << std::endl;
		//std::cout << "model_path : " << model_path << std::endl;
	}
}

int FTDetector::filterresult(std::vector<detect_result> &dl_results, std::vector<cv::Rect> &tr_results)
{
	auto it = tr_results.begin();
	while (it != tr_results.end())
	{
		bool isOverlap = false;
		for (const auto &dl : dl_results)
		{
			if (isOverlapping(*it, dl.box))
			{
				isOverlap = true;
				break;
			}
		}
		if (isOverlap)
		{
			it = tr_results.erase(it);
		}
		else
		{
			++it;
		}
	}
	return 0;
}

int FTDetector::FTinfer(cv::Mat &inferimg, std::vector<detect_result> &results)
{
	if ((ft_det_ == nullptr) || inferimg.empty() || (inferimg.rows != 512) || (inferimg.cols != 1920))
	{
		std::cerr << "error, please init first or check input data!" << std::endl;
		return -1;
	}

	int start_x = (inferimg.cols - 640) / 2;

	cv::Mat cropped_img = inferimg(cv::Rect(start_x, 0, 640, 512));

	int infer_error = ft_det_->run(cropped_img);
	if (infer_error != 0)
	{
		std::cerr << "error, please check HISI env!" << std::endl;
		return -1;
	}

	std::vector<int> ids;
	std::vector<cv::Rect> boxes;
	std::vector<float> confidences;
	std::vector<int> indices;
	std::vector<ObjectDetection> detection_results;

	Tensor output0 = ft_det_->getOutputTensor(0);
	Tensor output1 = ft_det_->getOutputTensor(1);

	FTpostprocess(img_width,
				  img_height,
				  num_classes,
				  3,
				  0,
				  conf_threshold,
				  anchors[0],
				  output1,
				  ids,
				  boxes,
				  confidences);

	FTpostprocess(img_width,
				  img_height,
				  num_classes,
				  3,
				  1,
				  conf_threshold,
				  anchors[1],
				  output0,
				  ids,
				  boxes,
				  confidences);

	cv::dnn::NMSBoxes(boxes, confidences, conf_threshold, nms_threshold, indices);
	for (size_t i = 0; i < indices.size(); ++i)
	{
		int idx = indices[i];
		cv::Rect box = boxes[idx];

		// remap box in src input size.
		auto remap_box = RemapBoxOnSrc(cv::Rect2d(box), img_width, img_height);
		ObjectDetection object_detection;
		object_detection.box = remap_box;
		object_detection.cls_id = ids[idx] + 1;
		object_detection.confidence = confidences[idx];
		detection_results.push_back(std::move(object_detection));

		detect_result dr;
		dr.box.x = object_detection.box.x + start_x;
		dr.box.y = object_detection.box.y;
		dr.box.width = static_cast<float>(object_detection.box.width);
		dr.box.height = static_cast<float>(object_detection.box.height);
		dr.classId = object_detection.cls_id;
		dr.confidence = object_detection.confidence;
		results.push_back(dr);
	}

	return 0;
}

FTDetector::~FTDetector()
{
	if (ft_det_)
	{
		delete ft_det_;
		ft_det_ = nullptr;
		free(model_path);
		model_path = nullptr;
	}

	//std::cout << "FT Alg finished." << std::endl;
}