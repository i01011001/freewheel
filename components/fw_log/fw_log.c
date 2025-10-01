#include <stdarg.h>
#include <stdio.h>

#include "fw_log.h"
#include "sdkconfig.h"

void FW_log_output(FW_log_level_t log_level, const char* format, ...)
{
    #if CONFIG_ENABLE_FW_LOG
    if(log_level <= CONFIG_FW_LOG_LEVEL )
    {
        va_list arg_list;
        va_start(arg_list, format);
        vprintf(format, arg_list);
        va_end(arg_list);
    }
#endif
}
