#pragma once

#if defined(__ANDROID__)
#include <android/log.h>
#include <cstdarg>

namespace bedrocktools::core::log {
inline constexpr const char* Tag = "Ephone";

template <typename... Args>
inline void print(int priority, const char* scope, const char* format, Args... args) noexcept {
    __android_log_print(priority, Tag, "[%s] %s", scope ? scope : "core", "");
    __android_log_print(priority, Tag, "[%s] ", scope ? scope : "core");
    __android_log_print(priority, Tag, format ? format : "(null)", args...);
}
} // namespace bedrocktools::core::log

#define EPHONE_LOGV(scope, ...) ::bedrocktools::core::log::print(ANDROID_LOG_VERBOSE, scope, __VA_ARGS__)
#define EPHONE_LOGD(scope, ...) ::bedrocktools::core::log::print(ANDROID_LOG_DEBUG, scope, __VA_ARGS__)
#define EPHONE_LOGI(scope, ...) ::bedrocktools::core::log::print(ANDROID_LOG_INFO, scope, __VA_ARGS__)
#define EPHONE_LOGW(scope, ...) ::bedrocktools::core::log::print(ANDROID_LOG_WARN, scope, __VA_ARGS__)
#define EPHONE_LOGE(scope, ...) ::bedrocktools::core::log::print(ANDROID_LOG_ERROR, scope, __VA_ARGS__)
#else
#define EPHONE_LOGV(...) ((void)0)
#define EPHONE_LOGD(...) ((void)0)
#define EPHONE_LOGI(...) ((void)0)
#define EPHONE_LOGW(...) ((void)0)
#define EPHONE_LOGE(...) ((void)0)
#endif
