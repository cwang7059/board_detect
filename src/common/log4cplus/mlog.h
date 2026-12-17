#ifndef __MLOG_H__
#define __MLOG_H__


#include <string>
#include <string.h>
#include "log4cplus/initializer.h"

void log4cplus_cfg_init(std::string logPath = std::string("mlog.log"));


#endif