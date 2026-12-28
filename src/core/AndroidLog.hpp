#pragma once

#if defined(__ANDROID__)
#include <android/log.h>
#include <cstdarg>
#include <cstdio>

namespace bedrocktools::core {

inline int log_print_android(int priority, const char* scope, const char* format, ...) noexcept {
    char message[1024]{};
    va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format ? format : "(null)", args);
    va_end(args);
    return __android_log_print(priority, "Ephone", "[%s] %s",
                               scope ? scope : "core", message);
}

} // namespace bedrocktools::core

#define EPHONE_LOGV(scope, fmt, ...) ::bedrocktools::core::log_print_android(ANDROID_LOG_VERBOSE, scope, fmt, ##__VA_ARGS__)
#define EPHONE_LOGD(scope, fmt, ...) ::bedrocktools::core::log_print_android(ANDROID_LOG_DEBUG,   scope, fmt, ##__VA_ARGS__)
#define EPHONE_LOGI(scope, fmt, ...) ::bedrocktools::core::log_print_android(ANDROID_LOG_INFO,    scope, fmt, ##__VA_ARGS__)
#define EPHONE_LOGW(scope, fmt, ...) ::bedrocktools::core::log_print_android(ANDROID_LOG_WARN,    scope, fmt, ##__VA_ARGS__)
#define EPHONE_LOGE(scope, fmt, ...) ::bedrocktools::core::log_print_android(ANDROID_LOG_ERROR,   scope, fmt, ##__VA_ARGS__)
#else
namespace bedrocktools::core {
inline int log_print_android(int, const char*, const char*, ...) noexcept { return 0; }
}
#define EPHONE_LOGV(...) ((void)0)
#define EPHONE_LOGD(...) ((void)0)
#define EPHONE_LOGI(...) ((void)0)
#define EPHONE_LOGW(...) ((void)0)
#define EPHONE_LOGE(...) ((void)0)
#endif
