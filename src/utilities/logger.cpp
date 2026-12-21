// logger.cpp

#include <atomic>
#include "component_log_levels.h"

static std::atomic<LogLevel> current_log_level = DEFAULT_LOG_LEVEL;
static ComponentLogLevels component_levels;

//--------------------------------
// Application-wide configuration
//--------------------------------
void setup_logging(LogLevel level) {
    set_log_level(level);
    reset_component_log_levels();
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
    return component_levels.put(tag, level);
}

// Returns the override, or the default if none exists
LogLevel get_log_level(const char *tag) {
    LogLevel level {};
    if (component_levels.get(tag, level)) {
        return level;
    }

    return get_log_level();
}

// Filters using the effective level
bool is_log_enabled(const char *tag, LogLevel level) {
    return level > LogLevel::NONE 
        && level <= get_log_level(tag);
}

// Renove an override
bool reset_log_level(const char *tag) {
    return component_levels.remove(tag);
}

// Removes all overrides 
void reset_component_log_levels() {
    component_levels.clear();
}
