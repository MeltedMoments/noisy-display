// logger.cpp

#include <atomic>
#include "logger.h"

static std::atomic<LogLevel> current_log_level = DEFAULT_LOG_LEVEL;

void setup_logging(LogLevel level) {
    set_log_level(level);
}


void set_log_level(LogLevel level) {
    current_log_level = level;
}


LogLevel get_log_level() {
    return current_log_level;
}


bool is_log_enabled(LogLevel level) {
    return level > LogLevel::NONE 
        && level <= current_log_level;
}