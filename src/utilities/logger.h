// logger.h
#pragma once

#include <cstdint>

enum class LogLevel : uint8_t {
    NONE = 0,
    ERROR,
    WARNING,
    INFO,
    DEBUG,
    VERBOSE, 
    TRACE
};

constexpr LogLevel  DEFAULT_LOG_LEVEL = LogLevel::INFO;

void setup_logging(LogLevel level = DEFAULT_LOG_LEVEL);

void set_log_level(LogLevel level);
LogLevel get_log_level();

bool is_log_enabled(LogLevel level);