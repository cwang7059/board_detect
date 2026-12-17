#ifndef _PROTOCOL_NODE_H_
#define _PROTOCOL_NODE_H_

#include <string>

#define	SUCCESS				"success"
#define ERROR_UNKNOW		"error"
#define ERROR_NOT_SUPPORT   "not support"

void make_response_str(uint16_t cmd,uint8_t code,char*repStr,int *msglen,const char* desc);
void make_response_str(uint16_t cmd,uint8_t code,const char* desc,std::string& resStr);

#endif