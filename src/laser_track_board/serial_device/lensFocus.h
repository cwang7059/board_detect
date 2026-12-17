#include "common.h"
#include "serial_common.h"
#include "netComm.h"

class LensFocusCtl:public cmdParser{
public:
    virtual int protocalParse(int fd,const char* ,int ,std::string&) {return 0;}

    
};