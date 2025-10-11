#ifndef FW_UDP_H
#define FW_UDP_H

#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define VIOLET "\033[35m"
#define GREY "\033[90m"
#define NOCOLOR "\033[0m"

#define FW_LOG(log_level, tag, color, fmt, ...)                                                                  \
    FW_log_output(log_level, "[%s] %s%s[%d]:%s" fmt "\r\n%s", tag, GREY, __FILENAME__, __LINE__, color, ##__VA_ARGS__, NOCOLOR)

#define FW_LOGE(tag, fmt, ...) FW_LOG(FW_LOG_LEVEL_E, tag, RED, fmt, ##__VA_ARGS__)
#define FW_LOGW(tag, fmt, ...) FW_LOG(FW_LOG_LEVEL_W, tag, YELLOW, fmt, ##__VA_ARGS__)
#define FW_LOGI(tag, fmt, ...) FW_LOG(FW_LOG_LEVEL_I, tag, GREEN, fmt, ##__VA_ARGS__)
#define FW_LOGD(tag, fmt, ...) FW_LOG(FW_LOG_LEVEL_D, tag, BLUE, fmt, ##__VA_ARGS__)
#define FW_LOGV(tag, fmt, ...) FW_LOG(FW_LOG_LEVEL_V, tag, VIOLET, fmt, ##__VA_ARGS__)

typedef enum
{
    FW_LOG_LEVEL_E,
    FW_LOG_LEVEL_W,
    FW_LOG_LEVEL_I,
    FW_LOG_LEVEL_D,
    FW_LOG_LEVEL_V
} FW_log_level_t;

void FW_log_output(FW_log_level_t log_level, const char* format, ...);

#endif
