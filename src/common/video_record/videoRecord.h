#pragma once
#include "asyncBase.h"
#include <memory>

#define SYS_MEM_RESERVE_SIZE 	(100*1024)
#define CHECK_SYS_MEM_HZ		(30)
#define MNT_PATH				"/mnt/"

typedef enum VideoRecordType {
	VIDEO_RECORD_RAW = 0,
	VIDEO_RECORD_YUV,
	VIDEO_RECORD_H264,
	VIDEO_RECORD_JPEG,

	VIDEO_RECORD_ALG_FRONT = 0,
	VIDEO_RECORD_ALG_BACK
}videoRecordType;

class VideoRecord 
{

public:
	VideoRecord(int viPipe, int viChn, int vencH264Chn = 1, int vencJpegChn = 2);
	~VideoRecord();

	void StartVideoRecord(videoRecordType videoType);
	void StopVideoRecord();
	void GetSysMemInfo(uint64_t &total_space, uint64_t &free_space, uint64_t &available_space, uint64_t &use_space);
	int  CheckSysMemState(uint64_t reserveMem);


private:
	std::unique_ptr<ThreadHelper> mVideoRecordThread;
	int mViPipe;
	int mViChn;
	int mVencH264Chn;
	int mVencJpegChn;
	int mFrameCount;

	bool mYuvStopFlag;
	bool mH264StopFlag;
	bool mJpegStopFlag;

	std::string mRecordDirName;
	std::string mRecordFileName;

	FILE *mH264Fp;

	int SaveYuvVideoFilePro();
	int SaveH264VideoFilePro();
	int SaveJpegVideoFilePro();

};


