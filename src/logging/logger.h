// logger.h
#pragma once

#include <cstdint>

#ifndef APP_LOG_LEVEL
#define APP_LOG_LEVEL 6
#endif

static_assert(
    APP_LOG_LEVEL >=0 && APP_LOG_LEVEL <=6,
    "Invalid APP_LOG_LEVEL"
);

enum class LogLevel : uint8_t {
    NONE            = 0,
    ERROR           = 1,
    WARNING         = 2,
    INFO            = 3,
    DEBUG           = 4,
    VERBOSE         = 5, 
    TRACE           = 6,
    NUM_LOG_LEVELS  = 7         // Not a level, but indicates last enum
};

constexpr LogLevel COMPILE_LOG_LEVEL = 
    static_cast<LogLevel>(APP_LOG_LEVEL);

#define LOG_IMPL(level, tag, ...) \
    do { \
        if (level <= COMPILE_LOG_LEVEL) { \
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
        } \
    } while (0)

#define LOG_IMPL_ERRNO(level, tag, error, ...) \
    do { \
        if (level <= COMPILE_LOG_LEVEL) { \
            const char* const log_impl_tag = (tag); \
            if (is_log_enabled(log_impl_tag, level)) { \
                log_message_with_errno( \
                    level, \
                    log_impl_tag, \
                    __FILE__, \
                    __LINE__, \
                    __func__, \
                    error, \
                    __VA_ARGS__ \
                ); \
            } \
        } \
    } while (0)

// Somewhat unconventional, but use lowercase for our logging macros
#define log_error(tag, ...) \
    LOG_IMPL(LogLevel::ERROR, tag, __VA_ARGS__)

#define log_error_with_errno(tag, error, ...) \
    LOG_IMPL_ERRNO(LogLevel::ERROR, tag, error, __VA_ARGS__)

#define log_warning(tag, ...) \
    LOG_IMPL(LogLevel::WARNING, tag, __VA_ARGS__)

#define log_info(tag, ...) \
    LOG_IMPL(LogLevel::INFO, tag, __VA_ARGS__)

#define log_debug(tag, ...) \
    LOG_IMPL(LogLevel::DEBUG, tag, __VA_ARGS__)

#define log_verbose(tag, ...) \
    LOG_IMPL(LogLevel::VERBOSE, tag, __VA_ARGS__)

#define log_trace(tag, ...) \
    LOG_IMPL(LogLevel::TRACE, tag, __VA_ARGS__)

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

void log_message_with_errno(
    LogLevel level,
    const char* tag,
    const char* file,
    int line,
    const char* function,
    int error,
    const char* format,
    ...
);

// Application-wide configuration
constexpr LogLevel  DEFAULT_LOG_LEVEL = LogLevel::INFO;

const char* loglevel_to_string(LogLevel level);
bool string_to_loglevel(const char* level_name, LogLevel& level);

void setup_logging(LogLevel level = DEFAULT_LOG_LEVEL);

void set_log_level(LogLevel level);
LogLevel get_log_level();

bool is_log_enabled(LogLevel level);

// Component-specific configurataion
bool set_log_level(const char* tag, LogLevel level);
LogLevel get_log_level(const char *tag);

bool is_log_enabled(const char* tag, LogLevel level);

bool reset_log_level(const char* tag);
void reset_component_log_levels();

bool is_log_tag_valid(const char* tag);