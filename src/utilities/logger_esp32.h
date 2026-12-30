// .h
#pragma once

#ifndef APP_LOG_LEVEL
#define APP_LOG_LEVEL 6
#endif

#include <Arduino.h>
#include "logger.h"

// static_assert(
//     APP_LOG_LEVEL >=0 && APP_LOG_LEVEL <=6,
//     "Invalid APP_LOG_LEVEL"
// );

// constexpr LogLevel COMPILE_LOG_LEVEL = 
//     static_cast<LogLevel>(APP_LOG_LEVEL);

// #define LOG_IMPL(level, tag, ...) \
//     do { \
//         if (level <= COMPILE_LOG_LEVEL) { \
//             const char* const log_impl_tag = (tag); \
//             if (is_log_enabled(log_impl_tag, level)) { \
//                 log_message( \
//                     level, \
//                     log_impl_tag, \
//                     __FILE__, \
//                     __LINE__, \
//                     __func__, \
//                     __VA_ARGS__ \
//                 ); \
//             } \
//         } \
//     } while (0)

// // Somewhat unconventional, but use lowercase for our logging macros
// #define log_error(tag, ...)                 \
//     LOG_IMPL(LogLevel::ERROR, tag, __VA_ARGS__)

// #define log_warning(tag, ...)               \
//     LOG_IMPL(LogLevel::WARNING, tag, __VA_ARGS__)

// #define log_info(tag, ...)                  \
//     LOG_IMPL(LogLevel::INFO, tag, __VA_ARGS__)

// #define log_debug(tag, ...)                 \
//     LOG_IMPL(LogLevel::DEBUG, tag, __VA_ARGS__)

// #define log_verbose(tag, ...)               \
//     LOG_IMPL(LogLevel::VERBOSE, tag, __VA_ARGS__)

// #define log_trace(tag, ...)                 \
//     LOG_IMPL(LogLevel::TRACE, tag, __VA_ARGS__)

// // Custom backend 
// void log_message(
//     LogLevel level,
//     const char* tag,
//     const char* file,
//     int line,
//     const char* function,
//     const char* format,
//     ...
// );