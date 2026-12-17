#include "nodeCommonDef.h"


int ioSerialWrite(deviceNode *devNode, const char *data, int length)
{
    return serialTool::serialSend(devNode->nodeFd,data,length);
}

int ioInetWrite(deviceNode *devNode, const char *data, int length)
{
    struct netDevice* netInfo = devNode->node.netInfo; 
    return netUdp::netUdpSend(devNode->nodeFd,data,length,netInfo->remoteIP,netInfo->remotePort);
}

int ioSerialClose(struct deviceNode * devNode){
    return serialTool::serialClose(devNode->nodeFd);
}

int ioInetClose(struct deviceNode * devNode){
    return netUdp::netclose(devNode->nodeFd);
}

int ioSerialInit(struct deviceNode *devNode, cmdParser *worker)
{
    struct serialDevice *info = devNode->node.serInfo;
    devNode->nodeFd = serialTool::serialToolInit(worker, info->devName, info->baudRate, info->flowCtl, info->dataBits, info->stopbit, info->parity);
    return devNode->nodeFd;
}

int ioInetInit(struct deviceNode *devNode, cmdParser *worker)
{
    struct netDevice *netInfo = devNode->node.netInfo;
    devNode->nodeFd = netUdp::createNew(netInfo->localIP, netInfo->localPort, worker);
    return devNode->nodeFd;
}
