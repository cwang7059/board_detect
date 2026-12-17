
#ifndef NETSOCKETCOMM_H
#define NETSOCKETCOMM_H
#include <memory>
#include <string>
#include <netinet/in.h>
#include <arpa/inet.h>

#define lcout (std::cout) << "["<<__FUNCTION__<< ":"<<__LINE__ << "]" 

class cmdParser{
public:
    explicit cmdParser(){}
    virtual ~cmdParser(){}

public:
    virtual int protocalParse(int fd,const char* ,int ,std::string&) {return 0;}
    virtual int protocalParse(int fd,const char* data,int length ,std::string& repStr,struct sockaddr_in remote) {
        return protocalParse(fd,data,length,repStr);
    }
    virtual std::string protocalSerial(const char* data,int length ) { return std::string(data, length); }
};

#endif
