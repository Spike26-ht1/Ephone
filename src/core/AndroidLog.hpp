#pragma once

#if defined(__ANDROID__)
#include <android/log.h>

#define EPHONE_LOGV(scope, fmt, ...) __android_log_print(ANDROID_LOG_VERBOSE, "Ephone", "[%s] " fmt, scope, ##__VA_ARGS__)
#define EPHONE_LOGD(scope, fmt, ...) __android_log_print(ANDROID_LOG_DEBUG,   "Ephone", "[%s] " fmt, scope, ##__VA_ARGS__)
#define EPHONE_LOGI(scope, fmt, ...) __android_log_print(ANDROID_LOG_INFO,    "Ephone", "[%s] " fmt, scope, ##__VA_ARGS__)
#define EPHONE_LOGW(scope, fmt, ...) __android_log_print(ANDROID_LOG_WARN,    "Ephone", "[%s] " fmt, scope, ##__VA_ARGS__)
#define EPHONE_LOGE(scope, fmt, ...) __android_log_print(ANDROID_LOG_ERROR,   "Ephone", "[%s] " fmt, scope, ##__VA_ARGS__)
#else
#define EPHONE_LOGV(...) ((void)0)
#define EPHONE_LOGD(...) ((void)0)
#define EPHONE_LOGI(...) ((void)0)
#define EPHONE_LOGW(...) ((void)0)
#define EPHONE_LOGE(...) ((void)0)
#endif
