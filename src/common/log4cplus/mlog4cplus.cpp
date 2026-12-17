#include "mlog.h"
#include "mlog4cplus.h"
#include "log4cplus/loggingmacros.h"


#ifdef __cplusplus
extern "C" {
#endif


#define LOG4CPLUS_NAME              "mlog"

static log4cplus::Logger mcpplog = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT(LOG4CPLUS_NAME));
void log4cplus_debug_print(const char *function, int line, const char *message)
{
    std::string log_message = "[" + std::string(function) + ":" + std::to_string(line) + "] " + message;
    LOG4CPLUS_DEBUG(mcpplog, LOG4CPLUS_TEXT(log_message.c_str()));
}

void log4cplus_error_print(const char *function, int line, const char *message)
{
    std::string log_message = "[" + std::string(function) + ":" + std::to_string(line) + "] " + message;
    LOG4CPLUS_ERROR(mcpplog, LOG4CPLUS_TEXT(log_message.c_str()));
}

void log4cplus_info_print(const char *function, int line, const char *message)
{
    std::string log_message = "[" + std::string(function) + ":" + std::to_string(line) + "] " + message;
    LOG4CPLUS_INFO(mcpplog, LOG4CPLUS_TEXT(log_message.c_str()));
}

#ifdef __cplusplus
}
#endif


