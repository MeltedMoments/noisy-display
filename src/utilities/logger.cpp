// logger.cpp

#include <atomic>
#include "logger.h"

static std::atomic<LogLevel> current_log_level = DEFAULT_LOG_LEVEL;

//--------------------------------
// Application-wide configuration
//--------------------------------
void setup_logging(LogLevel level) {
    set_log_level(level);
}


void set_log_level(LogLevel level) {
    current_log_level.store(level);
}


LogLevel get_log_level() {
    return current_log_level.load();
}


bool is_log_enabled(LogLevel level) {
    return level > LogLevel::NONE 
        && level <= get_log_level();
}

//--------------------------------
// Component-specific configurataion
//--------------------------------
// Create or update an override
bool set_log_level(const char *tag, LogLevel level) {
    return false;
}

// Returns the override, or the default if none exists
LogLevel get_log_level(const char *tag) {
    return LogLevel::NONE;
}

// Filters using the effective level
bool is_log_enabled(const char *tag, LogLevel level) {
    return false;
}

// Renove an override
bool reset_log_level(const char *tag) {
    return false;
}

// Removes all overrides 
void reset_component_log_levels() {

}

