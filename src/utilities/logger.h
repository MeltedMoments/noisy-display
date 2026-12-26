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
    TRACE,
    NUM_LOG_LEVELS          // Not a level, but indicates last enum
};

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