#include "mlog.h"


#include <log4cplus/consoleappender.h>
#include <log4cplus/fileappender.h>
#include <log4cplus/socketappender.h>
#include <log4cplus/spi/loggingevent.h>
#include <log4cplus/helpers/timehelper.h>
#include <log4cplus/layout.h>
#include <log4cplus/loglevel.h>
#include <log4cplus/helpers/loglog.h>
#include <log4cplus/thread/threads.h>

#include <iomanip>
#include <iostream>
#include <string.h>


#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/initializer.h>




#define LOG_FILE_NAME               "mlog.log"

#define LOG_DATE_FORMAT             "[%D{%y-%m-%d %H:%M:%S.%q}][%5p]"

#define LOG_LOCATION_FORMAT         "%m"

#define LOG_NEWLINE_FORMAT          "%n"

#define LOG_PATTERN   LOG_DATE_FORMAT LOG_LOCATION_FORMAT 







class LocalLayout:public log4cplus::Layout{
public:
    LocalLayout() = default;

    virtual void formatAndAppend(log4cplus::tostream& output,
        const log4cplus::spi::InternalLoggingEvent& event) override;

};

void LocalLayout::formatAndAppend(log4cplus::tostream &output, const log4cplus::spi::InternalLoggingEvent &event)
{
    std::tm tm;
    std::time_t t = std::chrono::system_clock::to_time_t(event.getTimestamp());
    localtime_r(&t, &tm);
    auto file = event.getFile();

    log4cplus::LogLevelManager levelManager;
    
    // 自定义格式：时间戳 - 日志级别 - 消息
    output << std::put_time(&tm, "[%y-%m-%d %H:%M:%S]")
//           << "[" << strrchr(file.data(),'/') + 1 <<  ":" << __LINE__ << "]" 
           << "[" << levelManager.toString(event.getLogLevel()) << "]"
           << event.getMessage();
}

void log4cplus_cfg_init(std::string logPath)
{
//    LogLog::getLogLog()->setInternalDebugging(false);

    try {
        log4cplus::tstring pattern = LOG4CPLUS_TEXT(LOG_PATTERN);

        // 终端打印输出
        log4cplus::helpers::SharedObjectPtr<log4cplus::Appender> console(new log4cplus::ConsoleAppender());
        console->setThreshold(log4cplus::DEBUG_LOG_LEVEL);
       
        //console->setLayout( std::unique_ptr<log4cplus::Layout>(new log4cplus::PatternLayout(pattern)));
        console->setLayout( std::unique_ptr<log4cplus::Layout>(new LocalLayout()));
        log4cplus::Logger::getRoot().addAppender(console); 

#ifdef  ENABLE_LOG_SOCKET
        
        
        log4cplus::helpers::SharedObjectPtr<log4cplus::Appender> socketAppender(new log4cplus::SocketAppender("localhost",10010));
        socketAppender->setThreshold(log4cplus::INFO_LOG_LEVEL);
        socketAppender->setLayout( std::unique_ptr<log4cplus::Layout>(new log4cplus::PatternLayout(pattern)));
        log4cplus::Logger::getRoot().addAppender(socketAppender); 
#endif


        // log4cplus::helpers::SharedObjectPtr<log4cplus::Appender> fileAppender(new log4cplus::RollingFileAppender(logPath,1024*1024*2,2,false));
        // fileAppender->setThreshold(log4cplus::INFO_LOG_LEVEL);
        // fileAppender->setLayout( std::unique_ptr<log4cplus::Layout>(new LocalLayout()));
        // log4cplus::Logger::getRoot().addAppender(fileAppender); 
    }
    catch(...) {
        log4cplus::Logger::getRoot().log(log4cplus::FATAL_LOG_LEVEL, LOG4CPLUS_TEXT("Exception occurred..."));
    }
}


