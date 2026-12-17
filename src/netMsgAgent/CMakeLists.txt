cmake_minimum_required(VERSION 2.8)

project(netMsgAgent)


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
else()
    message(FATAL_ERROR "target soc must be 3559 or 3516, use -DTARGET_SOC=xxx to specify it!")
endif()


#set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_SYSTEM_NAME Linux)

set(CMAKE_C_COMPILER ${cc})
set(CMAKE_CXX_COMPILER ${cxx})
set(CMAKE_STRIP ${strip})

set(CMAKE_CXX_FLAGS "-O3 -fPIC -fstack-protector -fstack-check -Wl,-z,relro,-z,now -fvisibility=hidden -Wextra -Wfatal-errors -DON_BOARD -fomit-frame-pointer -fstrict-aliasing -ffunction-sections -fdata-sections -ffast-math -fno-exceptions -fpermissive -fexceptions -D__NOTDIR_FILE__='\"$(subst $(dir $<),,$<)\"'")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DON_BOARD  -DSOCKLEN_T=socklen_t -D_LARGEFILE_SOURCE=1 -D_FILE_OFFSET_BITS=64 -DNO_OPENSSL=1 -DBSD=1 -g")

set(CMAKE_C_FLAGS "-g -O3 -fPIC -fstack-protector -fstack-check -Wl,-z,relro,-z,now -fvisibility=hidden -Wextra  -Wfatal-errors -DON_BOARD -D__NOTDIR_FILE__='\"$(subst $(dir $<),,$<)\"'")


set(CMAKE_EXE_LINKER_FLAGS "-pthread -lrt -ldl")

include_directories(
    ../common/
    ./node_device/
    ../common/rapidjson/
    ../common/serialport/
    ../common/log4cplus/
    ../common/netAgentComm/
    ../common/netBase/asynchronous
    ../common/netBase/socketBase
 	../../third_party/log4cplus/include
)

set (THIRD_LIB_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party)
message(${THIRD_LIB_PATH})
set(LIB_DIR ${THIRD_LIB_PATH}/log4cplus/lib)

link_directories(${LIB_DIR})


link_libraries(${COMM_LIB})
aux_source_directory(./ all_source)

aux_source_directory(../common/rapidjson/ all_source)
aux_source_directory(../common/log4cplus/ all_source)

aux_source_directory(../common/netBase/asynchronous all_source)
aux_source_directory(../common/netBase/socketBase all_source)
aux_source_directory(../common/serialport all_source)
aux_source_directory(../common/netAgentComm all_source)

aux_source_directory(./node_device all_source)


add_executable(netMsgAgent main.cpp ${all_source})


set (LINK_LIB_COMMON pthread dl m log4cplus)



target_link_libraries(netMsgAgent 
	${LINK_LIB_COMMON}
    -Wl,--gc-sections
)

add_custom_command(TARGET netMsgAgent POST_BUILD 
                    COMMAND ${CMAKE_STRIP}  -s $<TARGET_FILE:netMsgAgent>)