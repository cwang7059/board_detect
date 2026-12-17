#include "videoRecord.h"
#include "sysRunCfg.h"
#include "mpi_vi.h"
#include "mpi_sys.h"
#include "mpi_venc.h"
#include "hi_comm_venc.h"
#include <string>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <mutex>
#include <ctime>
#include <sys/statvfs.h>
#include <stdio.h>


using namespace std;

extern DevSysRunCfg  sysRunCfg;

std::mutex dirMutex;

// 递归创建目录
bool CreateDirectory(const string& path) {
    struct stat sb;

    if (stat(path.c_str(), &sb) == 0) {
        // 路径已经存在
        if (S_ISDIR(sb.st_mode)) {
            // 如果是目录，直接返回成功
            return true;
        } else {
            // 如果路径存在但不是目录（比如是一个文件），无法创建
            cerr << "Error: Path exists but is not a directory: " << path << endl;
            return false;
        }
    } else {
        // 路径不存在
        size_t last_slash = path.rfind('/');
        if (last_slash != string::npos && last_slash != 0) {
            string parent_dir = path.substr(0, last_slash);
            if (!CreateDirectory(parent_dir)) {
                return false;
            }
        }

        // 创建当前目录
        if (mkdir(path.c_str(), 0777) == 0) {
            return true;
        } else {
            cerr << "Error creating directory: " << path << endl;
            return false;
        }
    }
}

// 获取目录或文件的大小
long long GetDirectorySize(const string& path)
{
    long long total_size = 0;

    DIR* dir = opendir(path.c_str());
    if (!dir) {
		std::lock_guard<mutex> lock(dirMutex);
        cerr << "Error: Unable to open directory " << path << endl;
        return -1;
    }

    dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string name = entry->d_name;

        // 忽略当前目录（.）和父目录（..）
        if (name == "." || name == "..") {
            continue;
        }

        string full_path = path + "/" + name;

        struct stat st;
        if (lstat(full_path.c_str(), &st) < 0) {
			std::lock_guard<mutex> lock(dirMutex);
            cerr << "Error: Unable to get file status for " << full_path << endl;
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            // 如果是目录，递归计算其大小
            long long dir_size = GetDirectorySize(full_path);
            if (dir_size != -1) {
                total_size += dir_size;
            }
        } else if (S_ISREG(st.st_mode)) {
            // 如果是普通文件，累加其大小
            total_size += st.st_size;
        }
    }

    closedir(dir);
    return total_size;
}

bool DeleteDirectory(const string& path);
// 删除文件或目录
bool DeleteFileOrDirectory(const string& path)
{
    struct stat st;
    if (stat(path.c_str(), &st) < 0) {
        cerr << "Error: Unable to get file status for " << path << endl;
        return false;
    }

    if (S_ISDIR(st.st_mode)) {
        // 如果是目录，递归删除目录内容
        return DeleteDirectory(path);
    } else {
        // 删除文件
        int result = unlink(path.c_str());
        if (result < 0) {
            cerr << "Error: Unable to delete file " << path << endl;
        }
        return (result == 0);
    }
}

// 删除目录及其内容
bool DeleteDirectory(const string& path)
{
    DIR* dir = opendir(path.c_str());
    if (!dir) {
        cerr << "Error: Unable to open directory " << path << endl;
        return false;
    }

    dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string name = entry->d_name;
        if (name == "." || name == "..") {
            continue;
        }

        string full_path = path + "/" + name;

        // 递归删除子目录或文件
        if (!DeleteFileOrDirectory(full_path)) {
            closedir(dir);
            return false;
        }
    }

    closedir(dir);

    // 删除空目录
    int result = rmdir(path.c_str());
    if (result < 0) {
        cerr << "Error: Unable to delete directory " << path << endl;
        return false;
    }

    return true;
}

VideoRecord::VideoRecord(int viPipe, int viChn, int vencH264Chn, int vencJpegChn) :
	mVideoRecordThread(nullptr),
	mViPipe(viPipe),
	mViChn(viChn),
	mVencH264Chn(vencH264Chn),
	mVencJpegChn(vencJpegChn),
	mFrameCount(0),
	mH264Fp(nullptr),
	mYuvStopFlag(false),
	mH264StopFlag(false),
	mJpegStopFlag(false)
{

}

VideoRecord::~VideoRecord()
{
	StopVideoRecord();
}

void VideoRecord::StartVideoRecord(videoRecordType videoType)
{
    // 获取当前时间戳
    std::time_t current_time = std::time(nullptr);

    // 将时间戳转换为本地时间结构
    std::tm* timeinfo = std::localtime(&current_time);

    // 格式化时间
    char timeBuffer[80];
    std::strftime(timeBuffer, sizeof(timeBuffer), "%Y%m%d_%H%M%S", timeinfo);

	mRecordDirName.clear();
	mRecordFileName.clear();

	std::string algString;
	std::string dirString = MNT_PATH;
	if (sysRunCfg.recordAlgEn) {
		algString = dirString + "alg_back_";
	} else {
		algString = dirString + "alg_front_";
	}

	if  (videoType == VIDEO_RECORD_YUV) {
		mRecordDirName = algString + "yuv_" + timeBuffer; 
		CreateDirectory(mRecordDirName);
	
		VI_CHN_ATTR_S stChnAttr;
		HI_MPI_VI_GetChnAttr(mViPipe,mViChn,&stChnAttr);
		stChnAttr.u32Depth = 1;
		HI_MPI_VI_SetChnAttr(mViPipe,mViChn,&stChnAttr);

		sysRunCfg.yuvRecord = true;
		mYuvStopFlag = false;
		mVideoRecordThread.reset(new ThreadHelper(std::bind(&VideoRecord::SaveYuvVideoFilePro, this)));
		
	} else if (videoType == VIDEO_RECORD_H264) {
		mRecordDirName = algString + "h264_" + timeBuffer; 
		CreateDirectory(mRecordDirName);

		char fileName[40];
		sprintf(fileName, "%s/hisi.h264", mRecordDirName.c_str());
		
		mH264Fp = fopen(fileName, "wb");
		if (!mH264Fp) {
			return;
		}
		
		sysRunCfg.h264Record = true;

		VENC_RECV_PIC_PARAM_S recv_pic_param = {-1};
		HI_S32 s32Ret = HI_MPI_VENC_StartRecvFrame(mVencH264Chn, &recv_pic_param);
		if(s32Ret != HI_SUCCESS){
			ERR_PRT("HI_MPI_VENC_StartRecvFrame %d\n",recv_pic_param);
			return;
		}

		mH264StopFlag = false;
		mVideoRecordThread.reset(new ThreadHelper(std::bind(&VideoRecord::SaveH264VideoFilePro, this)));
	} else if (videoType == VIDEO_RECORD_JPEG) {
		mRecordDirName = algString + "jpeg_" + timeBuffer;
		CreateDirectory(mRecordDirName);

		sysRunCfg.jpegRecord = true;

		VENC_RECV_PIC_PARAM_S recv_pic_param = {-1};
		HI_S32 s32Ret = HI_MPI_VENC_StartRecvFrame(mVencJpegChn, &recv_pic_param);
		if(s32Ret != HI_SUCCESS){
			ERR_PRT("HI_MPI_VENC_StartRecvFrame %d\n",recv_pic_param);
			return;
		}

		mJpegStopFlag = false;
		mVideoRecordThread.reset(new ThreadHelper(std::bind(&VideoRecord::SaveJpegVideoFilePro, this)));
	}

}

void VideoRecord::StopVideoRecord()
{
	if (mVideoRecordThread) {
		mVideoRecordThread->thrstop();
		mVideoRecordThread.reset();
	}

	sysRunCfg.h264Record = false;
	sysRunCfg.jpegRecord = false;
	sysRunCfg.yuvRecord = false;

	mFrameCount = 0;

	if (mH264Fp) {
		fclose(mH264Fp);
		mH264Fp = nullptr;
	}
}

//单位KB
void VideoRecord::GetSysMemInfo(uint64_t &total_space, uint64_t &free_space, uint64_t &available_space, uint64_t &use_space)
{
    struct statvfs fs;

    // 获取 /tmp 目录的文件系统信息
    if (statvfs(MNT_PATH, &fs) != 0) {
        perror("statvfs");
        return;
    }

    // 计算剩余空间（以字节为单位）
    total_space = fs.f_frsize * fs.f_blocks / 1024;       // 总空间
    free_space = fs.f_frsize * fs.f_bfree / 1024;        			// 总空闲空间
    available_space = fs.f_frsize * fs.f_bavail /1024;  			// 可用空间（非 root 用户可用）
    use_space = total_space - available_space;
}

int VideoRecord::CheckSysMemState(uint64_t reserveMem)
{
	uint64_t total_space = 0, free_space = 0, available_space = 0, use_space = 0;
	GetSysMemInfo(total_space, free_space, available_space, use_space);

	if (available_space < reserveMem) {
		return -1;
	}

	return 0;
}

int VideoRecord::SaveYuvVideoFilePro()
{
	if (mYuvStopFlag) {
		usleep(1000*100);
		return 0;
	}

	VIDEO_FRAME_INFO_S pstFrameInfo;
	
	HI_S32 ret = HI_MPI_VI_GetChnFrame(mViPipe, mViChn, &pstFrameInfo, 1000);
	if (ret != HI_SUCCESS) {
		printf("HI_MPI_VI_GetChnFrame %x \n", ret);
		return -1;
	}

	int imageSize = pstFrameInfo.stVFrame.u32Height * pstFrameInfo.stVFrame.u32Stride[0];

	HI_U8 * puserData = (HI_U8 *)HI_MPI_SYS_Mmap(pstFrameInfo.stVFrame.u64PhyAddr[0], imageSize);
	if (!puserData) {
		HI_MPI_VI_ReleaseChnFrame(mViPipe, mViChn, &pstFrameInfo);
		return -1;		
	}

	char filename[256];

	sprintf(filename, "%s/frame_%04d.yuv", mRecordDirName.c_str(), mFrameCount);
	
	FILE *fp = fopen(filename, "wb");
	if (!fp) {
		HI_MPI_SYS_Munmap((HI_VOID *)puserData, imageSize);
		HI_MPI_VI_ReleaseChnFrame(mViPipe, mViChn, &pstFrameInfo);
		return 0;
	}

	fwrite(puserData, 1, imageSize, fp);

	fclose(fp);

	HI_MPI_SYS_Munmap((HI_VOID *)puserData, imageSize);

	ret = HI_MPI_VI_ReleaseChnFrame(mViPipe, mViChn, &pstFrameInfo);
	if (ret != HI_SUCCESS) {
		printf("HI_MPI_VI_ReleaseChnFrame falid ret %x \n", ret);
	}

	mFrameCount++;

	if (mFrameCount%CHECK_SYS_MEM_HZ == 0) {
		if (CheckSysMemState(SYS_MEM_RESERVE_SIZE) < 0) {
			mYuvStopFlag = true;
		}
	}

	return 0;
}

int VideoRecord::SaveH264VideoFilePro()
{
	if (mH264StopFlag) {
		usleep(100*100);
		return 0;
	}

    unsigned int frame_size = 0;
	VENC_CHN_STATUS_S venc_chn_status = {};
	HI_S32 s32Ret;

    while (1) {
        s32Ret = HI_MPI_VENC_QueryStatus(mVencH264Chn, &venc_chn_status);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_QueryStatus %x\n", s32Ret);
            return 0;
        }

        if (venc_chn_status.u32CurPacks > 0)
            break;

        usleep(20 * 1000);
    }

    if (venc_chn_status.u32CurPacks > 0)
    {
        VENC_STREAM_S venc_stream = {};
        venc_stream.u32PackCount = venc_chn_status.u32CurPacks;
        venc_stream.pstPack = (VENC_PACK_S *)malloc(sizeof(VENC_PACK_S) * venc_chn_status.u32CurPacks);
        if (venc_stream.pstPack == NULL)
        {
            ERR_PRT("error malloc VENC_PACK_S %d\n", venc_chn_status.u32CurPacks);
            free(venc_stream.pstPack);
            return 0;
        }

        s32Ret = HI_MPI_VENC_GetStream(mVencH264Chn, &venc_stream, 0);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_GetStream %x\n", s32Ret);
            free(venc_stream.pstPack);
            return 0;
        }
        
        for (HI_U32 i(0); i < venc_stream.u32PackCount; i++)
        {
           
            uint32_t packet_size = venc_stream.pstPack[i].u32Len - venc_stream.pstPack[i].u32Offset;

            fwrite(venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset, packet_size, 1, mH264Fp);
			fflush(mH264Fp);
        }
        
        s32Ret = HI_MPI_VENC_ReleaseStream(mVencH264Chn, &venc_stream);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_ReleaseStream %x\n", s32Ret);
        }
        free(venc_stream.pstPack);
		venc_stream.pstPack = NULL;
    }

	mFrameCount++;
	if (mFrameCount%CHECK_SYS_MEM_HZ == 0) {
		if (CheckSysMemState(SYS_MEM_RESERVE_SIZE) < 0) {
			mH264StopFlag = true;
			sysRunCfg.h264Record = false;
		}
	}

	return 0;
}

int VideoRecord::SaveJpegVideoFilePro()
{
	if (mJpegStopFlag) {
		usleep(100*100);
		return 0;
	}

    unsigned int frame_size = 0;
	VENC_CHN_STATUS_S venc_chn_status = {};
	HI_S32 s32Ret;

    while (1) {
        s32Ret = HI_MPI_VENC_QueryStatus(mVencJpegChn, &venc_chn_status);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_QueryStatus %x\n", s32Ret);
            return 0;
        }

        if (venc_chn_status.u32CurPacks > 0)
            break;

        usleep(20 * 1000);
    }

	char filename[256];
	sprintf(filename, "%s/frame_%04d.jpeg", mRecordDirName.c_str(), mFrameCount);
	FILE *fp = fopen(filename, "wb");
	if (!fp) {
		return 0;
	}


    if (venc_chn_status.u32CurPacks > 0)
    {
        VENC_STREAM_S venc_stream = {};
        venc_stream.u32PackCount = venc_chn_status.u32CurPacks;
        venc_stream.pstPack = (VENC_PACK_S *)malloc(sizeof(VENC_PACK_S) * venc_chn_status.u32CurPacks);
        if (venc_stream.pstPack == NULL)
        {
            ERR_PRT("error malloc VENC_PACK_S %d\n", venc_chn_status.u32CurPacks);
            free(venc_stream.pstPack);
			fclose(fp);
            return 0;
        }

        s32Ret = HI_MPI_VENC_GetStream(mVencJpegChn, &venc_stream, 1000);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_GetStream %x\n", s32Ret);
            free(venc_stream.pstPack);
			fclose(fp);
            return 0;
        }

        for (HI_U32 i(0); i < venc_stream.u32PackCount; i++)
        {
           
            uint32_t packet_size = venc_stream.pstPack[i].u32Len - venc_stream.pstPack[i].u32Offset;

            fwrite(venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset, packet_size, 1, fp);
			fflush(fp);
        }
        
        s32Ret = HI_MPI_VENC_ReleaseStream(mVencJpegChn, &venc_stream);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_ReleaseStream %x\n", s32Ret);
        }
		
		if (venc_stream.pstPack) {
			free(venc_stream.pstPack);
			venc_stream.pstPack = NULL;
		}
    }
	fclose(fp);
	mFrameCount++;

	if (mFrameCount%CHECK_SYS_MEM_HZ == 0) {
		if (CheckSysMemState(SYS_MEM_RESERVE_SIZE) < 0) {
			mJpegStopFlag = true;
			sysRunCfg.jpegRecord = false;
		}
	}

	return 0;
}


