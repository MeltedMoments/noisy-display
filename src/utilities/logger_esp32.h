// logger_esp32.h
#pragma once

#include <Arduino.h>
// #include <esp_log.h>
#include "logger.h"

#define LOG_IMPL(level, tag, ...) \
    do { \
        const char* const log_impl_tag = (tag); \
        if (is_log_enabled(log_impl_tag, level)) { \
            log_message( \
                level, \
                log_impl_tag, \
                __FILE__, \
                __LINE__, \
                __func__, \
                __VA_ARGS__ \
            ); \
        } \
    } while (0)

// Somewhat unconventional, but use lowercase for our logging macros
#define log_error(tag, ...)                 \
    LOG_IMPL(LogLevel::ERROR, tag, __VA_ARGS__)

#define log_warning(tag, ...)               \
    LOG_IMPL(LogLevel::WARNING, tag, __VA_ARGS__)

#define log_info(tag, ...)                  \
    LOG_IMPL(LogLevel::INFO, tag, __VA_ARGS__)

#define log_debug(tag, ...)                 \
    LOG_IMPL(LogLevel::DEBUG, tag, __VA_ARGS__)

#define log_verbose(tag, ...)               \
    LOG_IMPL(LogLevel::VERBOSE, tag, __VA_ARGS__)

#define log_trace(tag, ...)                 \
    LOG_IMPL(LogLevel::TRACE, tag, "[TRACE]" __VA_ARGS__)

// #define LOG_IMPL(level, backend, tag, ...)      \
//     do {                                        \
//         const char* const log_impl_tag = (tag); \
//         if (is_log_enabled(log_impl_tag, level)) { \
//             backend(log_impl_tag, __VA_ARGS__);    \
//         }                                       \
//     } while (0);


// // Somewhat unconventional, but use lowercase for our logging macros
// #define log_error(tag, ...)                 \
//     LOG_IMPL(LogLevel::ERROR, ESP_LOGE, tag, __VA_ARGS__)

// #define log_warning(tag, ...)               \
//     LOG_IMPL(LogLevel::WARNING, ESP_LOGW, tag, __VA_ARGS__)

// #define log_info(tag, ...)                  \
//     LOG_IMPL(LogLevel::INFO, ESP_LOGI, tag, __VA_ARGS__)

// #define log_debug(tag, ...)                 \
//     LOG_IMPL(LogLevel::DEBUG, ESP_LOGD, tag, __VA_ARGS__)

// #define log_verbose(tag, ...)               \
//     LOG_IMPL(LogLevel::VERBOSE, ESP_LOGV, tag, __VA_ARGS__)

// #define log_trace(tag, ...)                 \
//     LOG_IMPL(LogLevel::TRACE, ESP_LOGV, tag, "[TRACE]" __VA_ARGS__)

// Custom backend 
void log_message(
    LogLevel level,
    const char* tag,
    const char* file,
    int line,
    const char* function,
    const char* format,
    ...
);