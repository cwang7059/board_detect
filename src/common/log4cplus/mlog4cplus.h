
#ifndef __MLOG4CPLUS_H_
#define __MLOG4CPLUS_H_
#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#define INFO_PRT(format, ...) \
{\
    do {\
        char log_buffer[2048]; \
        snprintf(log_buffer, sizeof(log_buffer) - 1, format, ##__VA_ARGS__); \
        log4cplus_info_print(__func__, __LINE__, log_buffer); \
    }while(0);\
}


#define ERR_PRT(format, ...) \
{\
    do {\
        char log_buffer[2048]; \
        snprintf(log_buffer, sizeof(log_buffer) - 1, format, ##__VA_ARGS__); \
        log4cplus_error_print(__func__, __LINE__, log_buffer);\
    }while(0);\
}

#define DEBUG_PRT(format, ...) \
{\
    do {\
        char log_buffer[2048]; \
        snprintf(log_buffer, sizeof(log_buffer) - 1, format, ##__VA_ARGS__); \
        log4cplus_debug_print(__func__, __LINE__, log_buffer);\
    }while(0);\
}





    extern void log4cplus_debug_print(const char* function, int line, const char* message);
    extern void log4cplus_error_print(const char* function, int line, const char* message);
    extern void log4cplus_info_print(const char *function, int line, const char *message);

#ifdef __cplusplus
}
#endif
#endif