#include "liveMediaStream.h"
#include "rtsp_h264_file.h"
#include "sample_comm.h"
#include "mlog4cplus.h"

#include "xop/RtspServer.h"
#include "net/Timer.h"

#include <thread>
#include <memory>
#include <iostream>
#include <string>

hisiH264Stream::hisiH264Stream(int chn):chn(chn)
{

}

hisiH264Stream::~hisiH264Stream()
{
}

// hisiH264Stream::~hisiH264Stream()
// {

// }


int hisiH264Stream::readFrame(char *inBuf, int inBufSize,uint64_t* pts,int *frame_type)
{
    unsigned int frame_size = 0;
	VENC_CHN_STATUS_S venc_chn_status = {};
	HI_S32 s32Ret;

    while (1)
    {
        s32Ret = HI_MPI_VENC_QueryStatus(chn, &venc_chn_status);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_QueryStatus %x\n", s32Ret);
            return 0;
        }

        if (venc_chn_status.u32CurPacks > 0)
            break;

        //usleep(20 * 1000);
    //    INFO_PRT("wait frame\n");
    }

    // INFO_PRT("venc_chn_status.u32CurPacks %d\n", venc_chn_status.u32CurPacks);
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

        s32Ret = HI_MPI_VENC_GetStream(chn, &venc_stream, 0);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_GetStream %x\n", s32Ret);
            free(venc_stream.pstPack);
            return 0;
        }

        
        for (HI_U32 i(0); i < venc_stream.u32PackCount; i++)
        {
           
            uint32_t packet_size = venc_stream.pstPack[i].u32Len - venc_stream.pstPack[i].u32Offset;
            if(packet_size + frame_size > (uint32_t)inBufSize){
				ERR_PRT("rtsp read buffer is not enough\n");
                frame_size = -1;
                break;
            }
            memcpy(inBuf + frame_size, venc_stream.pstPack[i].pu8Addr + venc_stream.pstPack[i].u32Offset, packet_size);
            frame_size += packet_size;

			if (venc_stream.pstPack[i].DataType.enH264EType == H264E_NALU_IDRSLICE)
			{
				*frame_type = 1;
			}	     
        }
        
        
        *pts = venc_stream.pstPack[0].u64PTS;
        s32Ret = HI_MPI_VENC_ReleaseStream(chn, &venc_stream);
        if (s32Ret != HI_SUCCESS)
        {
            ERR_PRT("error HI_MPI_VENC_ReleaseStream %x\n", s32Ret);
        }
        free(venc_stream.pstPack);
    }
    return frame_size;
}


void hisiH264Stream::reqIDRFrame()
{
    HI_S32 ret = HI_MPI_VENC_RequestIDR(chn,HI_TRUE);
    if(ret != HI_SUCCESS){
        ERR_PRT("error HI_MPI_VENC_RequestIDR %x\n",ret);
    }
}


int hisiH264Stream::readStreamCheckAsFile(char *inBuf, int bytes_read)
{
    // if(m_file == NULL) {
	// 	return -1;
	// }

	// int bytes_read = (int)fread(inBuf, 1, inBuf_size, m_file);
	// if(bytes_read == 0) {
	// 	fseek(m_file, 0, SEEK_SET); 
	// 	m_count = 0;
	// 	m_bytes_used = 0;
	// 	bytes_read = (int)fread(inBuf, 1, inBuf_size, m_file);
	// 	if(bytes_read == 0)         {            
	// 		this->Close();
	// 		return -1;
	// 	}
	// }

	bool is_find_start = false, is_find_end = false;
	int i = 0, start_code = 3;
	//*end = false;

	for (i=0; i<bytes_read-5; i++) {
		if(inBuf[i] == 0 && inBuf[i+1] == 0 && inBuf[i+2] == 1) {
			start_code = 3;
		}
		else if(inBuf[i] == 0 && inBuf[i+1] == 0 && inBuf[i+2] == 0 && inBuf[i+3] == 1) {
			start_code = 4;
		}
		else  {
			continue;
		}
        
		if (((inBuf[i+start_code]&0x1F) == 0x5 || (inBuf[i+start_code]&0x1F) == 0x1) 
			&& ((inBuf[i+start_code+1]&0x80) == 0x80)) {
			is_find_start = true;
			i += 4;
			break;
		}
	}

	for (; i<bytes_read-5; i++) {
		if(inBuf[i] == 0 && inBuf[i+1] == 0 && inBuf[i+2] == 1)
		{
			start_code = 3;
		}
		else if(inBuf[i] == 0 && inBuf[i+1] == 0 && inBuf[i+2] == 0 && inBuf[i+3] == 1) {
			start_code = 4;
		}
		else   {
			continue;
		}
        
		if (((inBuf[i+start_code]&0x1F) == 0x7) || ((inBuf[i+start_code]&0x1F) == 0x8) 
			|| ((inBuf[i+start_code]&0x1F) == 0x6)|| (((inBuf[i+start_code]&0x1F) == 0x5 
			|| (inBuf[i+start_code]&0x1F) == 0x1) &&((inBuf[i+start_code+1]&0x80) == 0x80)))  {
			is_find_end = true;
			break;
		}
	}

	// bool flag = false;
	// if(is_find_start && !is_find_end && m_count>0) {        
	// 	flag = is_find_end = true;
	// 	i = bytes_read;
	// 	*end = true;
	// }

	// if(!is_find_start || !is_find_end) {
	// //	this->Close();
    //     ERR_PRT("++++++++++++++++++\n");
	// 	return -1;
	// }

	int size = (i<=bytes_read ? i : bytes_read);
//	memcpy(in_buf, m_buf, size); 

	// if(!flag) {
	// 	m_count += 1;
	// 	m_bytes_used += i;
	// }
	// else {
	// 	m_count = 0;
	// 	m_bytes_used = 0;
	// }

//	fseek(m_file, m_bytes_used, SEEK_SET);
	return size;
}

void SendFrameThread(xop::RtspServer* rtsp_server, xop::MediaSessionId session_id, hisiH264Stream* h264);
void SendFrameThreadV2(xop::RtspServer* rtsp_server, xop::MediaSessionId session_id, H264File* h264);



bool isSending = false;

int rtsp_server_init()
{	
	
	class hisiH264Stream h264Stream(0);

	std::string suffix = "live";
	std::string ip = "192.168.1.173";
	std::string port = "554";
	std::string rtsp_url = "rtsp://" + ip + ":" + port + "/" + suffix;
	
	std::shared_ptr<xop::EventLoop> event_loop(new xop::EventLoop());
	std::shared_ptr<xop::RtspServer> server = xop::RtspServer::Create(event_loop.get());

	if (!server->Start("0.0.0.0", atoi(port.c_str()))) {
		printf("RTSP Server listen on %s failed.\n", port.c_str());
		return 0;
	}

#ifdef AUTH_CONFIG
	server->SetAuthConfig("-_-", "admin", "12345");
#endif

	xop::MediaSession *session = xop::MediaSession::CreateNew("live"); 
	session->AddSource(xop::channel_0, xop::H264Source::CreateNew(22)); 
	//session->StartMulticast(); 
	session->AddNotifyConnectedCallback([&] (xop::MediaSessionId sessionId, std::string peer_ip, uint16_t peer_port){
		printf("RTSP client connect, ip=%s, port=%hu \n", peer_ip.c_str(), peer_port);
		h264Stream.reqIDRFrame();
        isSending = true;
	});
   
	session->AddNotifyDisconnectedCallback([&](xop::MediaSessionId sessionId, std::string peer_ip, uint16_t peer_port) {
		printf("RTSP client disconnect, ip=%s, port=%hu \n", peer_ip.c_str(), peer_port);
        isSending = false;
	});

	xop::MediaSessionId session_id = server->AddSession(session);
         
	std::thread t1(SendFrameThread, server.get(), session_id, &h264Stream);
	t1.detach(); 

	std::cout << "Play URL: " << rtsp_url << std::endl;

	while (1) {
		xop::Timer::Sleep(100);
	}

	getchar();
	return 0;
}

void SendFrameThread(xop::RtspServer* rtsp_server, xop::MediaSessionId session_id, hisiH264Stream* h264)
{       
	// int buf_size = 2000000;
	// std::unique_ptr<uint8_t> frame_buf(new uint8_t[buf_size]);

	xop::AVFrame videoFrame(2000000);
    unsigned long pts = 0;
    int type = 0;
	uint64_t last = 0;
	bool needIDR = false;
	uint32_t atPts = xop::H264Source::GetTimestamp();
//	FILE *fp = fopen("media/rtspSend.h264","wb+");
	while(1) {
		// if(isSending == false){
		// 	std::this_thread::sleep_for(std::chrono::milliseconds(50));
		// 	needIDR = true;
		// 	continue;
		// }


		//bool end_of_frame = false;
		int frame_size = h264->readFrame((char*)videoFrame.buffer.get(), 2000000,&pts,&type);
		// if(needIDR == true && type != 1){
		// 	continue;
		// }
		//needIDR = false;

        //int h264_size  = h264->readStreamCheckAsFile((char*)frame_buf.get(),frame_size);
		uint64_t ll = (pts + 50)/100*9;
		if(frame_size > 0) {
			
			videoFrame.type = 0; 
			videoFrame.size = frame_size;
			videoFrame.timestamp = ll;
			
			//int writesize = fwrite(frame_buf.get(),1,frame_size,fp);
		
			//videoFrame.buffer.reset(new uint8_t[videoFrame.size]);    
			//memcpy(videoFrame.buffer.get(), frame_buf.get(), videoFrame.size);
			rtsp_server->PushFrame(session_id, xop::channel_0, videoFrame);
	
		}
		else {
            //std::cout << "error readFrame \n"<< frame_size;
			break;
		}
	}
//	fclose(fp);
}

