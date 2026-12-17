#ifndef _NODE_COMMON_DEF_H_
#define _NODE_COMMON_DEF_H_

#include <functional>
#include <sys/stat.h>

#include "serial_common.h"
#include "netBase.h"

struct serialDevice{
    char    devName[32];
    int     baudRate;
    int     stopbit;
    int     parity;
    int     flowCtl;
    int     dataBits;
    int     devFD;
};

struct netDevice{
    char    localIP[32];
    int     localPort;
    
    // udp 默认的发送目标地址。如果需要发送其他地址，可修改remoteIP，remotePort
    char    remoteIP[32];
    int     remotePort;
};

enum DEVTYPE{
    DEV_SERIAL,
    DEV_NETUDP,
    DEV_DEVNULL,
};

typedef std::function<int(struct deviceNode *,const char*,int)>   nodeWrite;
typedef std::function<int(struct deviceNode *)>                   nodeClose;
typedef std::function<int(struct deviceNode *,cmdParser*)>        nodeInit;

struct deviceNode{
    int                         nodeFd;
    int                         nodeIndex;
    union nodeInfo
    {
        struct serialDevice*     serInfo;
        struct netDevice*        netInfo;
    }node;


    nodeWrite                  ioWrite;
    nodeClose                  ioClose;
    nodeInit                   ioInit;
};


int ioSerialWrite(struct deviceNode *,const char*,int);
int ioInetWrite(struct deviceNode *,const char*,int);

int ioSerialClose(struct deviceNode * devNode);
int ioInetClose(struct deviceNode * devNode);


int ioSerialInit(struct deviceNode *devNode ,cmdParser* worker);
int ioInetInit(struct deviceNode *devNode ,cmdParser* worker);

#endif