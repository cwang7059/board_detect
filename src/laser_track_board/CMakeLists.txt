cmake_minimum_required(VERSION 2.8)

project(laser_track)
#-fno-rtti -fno-exceptions
# set(OpenCV_DIR /home/wyh/Work/Project/Hisi3559A_Yolov3/third_party/opencv3/share/OpenCV)
#set(CMAKE_PREFIX_PATH "/home/wyh/Work/Project/Hisi3559A_Yolov3/third_party/opencv3/share/OpenCV")

#set(PROJECT_SOURCE_DIR "/home/wyh/Work/Project/Hisi3559A_Yolov3")

set(ENV{PKG_CONFIG_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/opencv3.4.16/lib/pkgconfig)
find_package(OpenMP REQUIRED)
if(OpenMP_FOUND)
    set(CMAKE_C_FLAGS ${CMAKE_C_FLAGS}, ${OPENMP_C_FLAGS})
    set(CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS}, ${OPENMP_CXX_FLAGS})
else()
    message(FATAL_ERROR "openmp not found!")
endif()

#find_package(PkgConfig REQUIRED)
#pkg_check_modules(OPENCV REQUIRED IMPORTED_TARGET opencv)
#if(${OPENCV_FOUND})
#    MESSAGE(${PKG_CONFIG_EXECUTABLE})
#    MESSAGE(${OPENCV_LIBRARIES})
#    MESSAGE(${OPENCV_LINK_LIBRARIES})
#endif()

#find_package(OpenCV REQUIRED)
# 打印opencv的相关信息
#message(STATUS "OpenCV library status:")
#message(STATUS "    version: ${OpenCV_VERSION}")
#message(STATUS "    libraries: ${OpenCV_LIBS}")
#message(STATUS "    include path: ${OpenCV_INCLUDE_DIRS}")


set(TARGET_SOC "3559")

if(NOT DEFINED TARGET_SOC)
    message(FATAL_ERROR "target soc not defined, use -DTARGET_SOC=xxx to specify it!")
endif()

if(${TARGET_SOC} STREQUAL "3559")
    set(lib_3559 "lib_3559")
    set(cc "aarch64-himix100-linux-gcc")
    set(cxx "aarch64-himix100-linux-g++")
    set(strip "aarch64-himix100-linux-strip")
elseif(${TARGET_SOC} STREQUAL "3516")
    set(hisi_lib "lib_3516")
    set(cc "arm-himix200-linux-gcc")
    set(cxx "arm-himix200-linux-g++")
    set(strip "arm-himix200-linux-strip")
else()
    message(FATAL_ERROR "target soc must be 3559 or 3516, use -DTARGET_SOC=xxx to specify it!")
endif()


#set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_SYSTEM_NAME Linux)

set(CMAKE_C_COMPILER ${cc})
set(CMAKE_CXX_COMPILER ${cxx})
set(CMAKE_STRIP_COMPILER ${strip})

set(CMAKE_CXX_FLAGS "-O3 -fPIC -fstack-protector -fstack-check -Wl,-z,relro,-z,now -fvisibility=hidden -Wextra -Wfatal-errors -DON_BOARD -fomit-frame-pointer -fstrict-aliasing -ffunction-sections -fdata-sections -ffast-math -fno-exceptions -fpermissive -fexceptions -D__NOTDIR_FILE__='\"$(subst $(dir $<),,$<)\"'")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DON_BOARD  -DSOCKLEN_T=socklen_t -D_LARGEFILE_SOURCE=1 -D_FILE_OFFSET_BITS=64 -DNO_OPENSSL=1 -DBSD=1 -g")

set(CMAKE_C_FLAGS "-g -O3 -fPIC -fstack-protector -fstack-check -Wl,-z,relro,-z,now -fvisibility=hidden -Wextra  -Wfatal-errors -DON_BOARD -D__NOTDIR_FILE__='\"$(subst $(dir $<),,$<)\"'")

#define SENSOR0_TYPE  		HK_LVDS_2K
#define SENSOR1_TYPE  		SAMPLE_SNS_TYPE_BUTT
#define SENSOR2_TYPE  		SAMPLE_SNS_TYPE_BUTT
#define SENSOR3_TYPE  		SAMPLE_SNS_TYPE_BUTT
#define SENSOR4_TYPE  		SAMPLE_SNS_TYPE_BUTT
#define SENSOR5_TYPE  		SAMPLE_SNS_TYPE_BUTT
#define SENSOR6_TYPE  		SAMPLE_SNS_TYPE_BUTT
#define SENSOR7_TYPE  		SAMPLE_SNS_TYPE_BUTT
#add_definitions(-DGW_8LANE_DATA=1)

set(CMAKE_EXE_LINKER_FLAGS "-pthread -lrt -ldl")

include_directories(
    ./trackAlgor
    ./sys_init
    ./rtsp
    ./serial_device
    ./videoGraphics
    ../common/algorBase/
    ../common/netAgentComm/
 	../common/log4cplus/
    ../common/serialport/
    ../common/rapidjson/
    ../common/netBase/asynchronous
    ../common/netBase/socketBase
    ../common/hisi_sample_comm
    ../common/live55Rtsp/3rdpart
    ../common/live55Rtsp
    ../common/video_record
 	../../third_party/log4cplus/include
    ../../third_party/ffmpeg-4.3.1/include
    ../../third_party/opencv3.4.16/include/
    ../../third_party/hisi_031/include/
    ../../third_party/eigen3/
    ../../third_party/eigen3/Eigen

#     ../../third_party/opencv3.4.16/include/opencv
#     ../../third_party/opencv3.4.16/include/opencv2
)

set (THIRD_LIB_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party)
message(${THIRD_LIB_PATH})
set(LIB_DIR ${THIRD_LIB_PATH}/hisi_031/lib 
	${THIRD_LIB_PATH}/opencv3.4.16/lib 
	${THIRD_LIB_PATH}/ffmpeg-4.3.1/lib
	${THIRD_LIB_PATH}/log4cplus/lib
#    ${THIRD_LIB_PATH}/sdl2/lib
#    ${THIRD_LIB_PATH}/live555/lib
)

link_directories(${LIB_DIR})


link_libraries(${COMM_LIB})
aux_source_directory(./ all_source)
aux_source_directory(../common/hisi_sample_comm all_source)
aux_source_directory(../common/algorBase/ all_source)
aux_source_directory(../common/log4cplus/ all_source)
aux_source_directory(../common/netBase/asynchronous all_source)
aux_source_directory(../common/netBase/socketBase all_source)
aux_source_directory(../common/serialport all_source)
aux_source_directory(../common/rapidjson all_source)
aux_source_directory(../common/netAgentComm all_source)
aux_source_directory(../common/live55Rtsp/net all_source)
aux_source_directory(../common/live55Rtsp/xop all_source)
aux_source_directory(../common/video_record all_source)
aux_source_directory(./serial_device all_source)
aux_source_directory(./trackAlgor all_source)
aux_source_directory(./sys_init all_source)
aux_source_directory(./videoGraphics all_source)
aux_source_directory(./rtsp all_source)
aux_source_directory(./serial_device all_source)

add_executable(${PROJECT_NAME} main.cpp ${all_source})



set (LINK_LIB_ISP isp _hiawb _hiae _hidrc _hidehaze _hildci)
set (LINK_LIB_SENSOR sns_HK2048 sns_SAP1920x1440 sns_HK2048x720 sns_imx477 sns_imx290 sns_imx334 sns_iray384 sns_vs1080p sns_imx334_slave sns_imx277_slvs)
set (LINK_LIB_HISIV  mpi aacdec aacenc detail_ap dnvqe dpu_match dpu_rect dsp hdmi hdr_ap hi_cipher hiavslut hifisheyecalibrate ive md mfnr_ap mpi_photo pciv)
set (LINK_LIB_FFMPEG avcodec swscale avfilter avformat avutil avcodec swresample)
set (LINK_LIB_OPENCV opencv_world libjasper libjpeg-turbo libprotobuf libwebp quirc zlib libpng tegra_hal)
set (LINK_LIB_COMMON pthread dl m OpenMP::OpenMP_CXX log4cplus)
#这里svpruntime库必须使用静态库。动态库链接不到，为什么？
set (LINK_LIB_NNIE  pos_query securec sfnr_ap svpruntime.a tde upvqe VoiceEngine nnie)
#set (LINK_LIB_NANOMSG nanomsg)
#set (LINK_LIB_TOOL SDL2 freetype SDL2_ttf)
set (LINK_LIB_RTSP liveMedia groupsock BasicUsageEnvironment UsageEnvironment)


target_link_libraries(${PROJECT_NAME} 
	${LINK_LIB_ISP}  
	${LINK_LIB_SENSOR} 
	${LINK_LIB_HISIV} 
#	${LINK_LIB_FFMPEG} 
	${LINK_LIB_OPENCV} 
	${LINK_LIB_COMMON}
	${LINK_LIB_NNIE}
#	${LINK_LIB_NANOMSG}
    ${LINK_LIB_TOOL}
#    ${LINK_LIB_RTSP}
    -Wl,--gc-sections
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_STRIP_COMPILER} $<TARGET_FILE:${PROJECT_NAME}>)
