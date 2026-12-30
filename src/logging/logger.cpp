// logger.cpp

#include <atomic>
#include <array>
#include <cstdarg>

#include "logger.h"
#include "component_log_levels.h"

static std::atomic<LogLevel> current_log_level = DEFAULT_LOG_LEVEL;
static ComponentLogLevels component_levels;

static constexpr const char* LOG_LEVEL_NAMES[] = {
    "NONE",
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG",
    "VERBOSE",
    "TRACE"
};

static constexpr std::size_t LOG_LEVEL_COUNT =
    sizeof(LOG_LEVEL_NAMES) / sizeof(LOG_LEVEL_NAMES[0]);

static_assert(
    LOG_LEVEL_COUNT == static_cast<std::size_t>(LogLevel::NUM_LOG_LEVELS),
    "Log level names table does not match LogLevel enum"
);


//--------------------------------
// 
//--------------------------------

void log_message_with_errno(
    LogLevel level,
    const char* tag,
    const char* file,
    int line,
    const char* function,
    int error,
    const char* format,
    ...
) {
    char message[256];

    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    log_message(
        level,
        tag,
        file, 
        line, 
        function,
        "%s: [%d] %s",
        message,
        error,
        std::strerror(error)
    );
}

//--------------------------------
// LogLevel to string converions
//--------------------------------
const char* loglevel_to_string(LogLevel level) {
    if (level >= LogLevel::NUM_LOG_LEVELS) {
        return "???";
    }
    return LOG_LEVEL_NAMES[static_cast<std::size_t>(level)];
}

bool string_to_loglevel(const char* level_name, LogLevel& level) {
    if (level_name == nullptr) {
        return false;
    }

    for (std::size_t i = 0; i < LOG_LEVEL_COUNT; i++) {
        if (strcmp(LOG_LEVEL_NAMES[i], level_name) == 0) {
            level = static_cast<LogLevel>(i);
            return true;
        }
    }
    return false;
}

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
bool set_log_level(const char* tag, LogLevel level) {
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
bool is_log_enabled(const char* tag, LogLevel level) {
    return level > LogLevel::NONE 
        && level <= get_log_level(tag);
}

// Renove an override
bool reset_log_level(const char* tag) {
    return component_levels.remove(tag);
}

// Removes all overrides 
void reset_component_log_levels() {
    component_levels.clear();
}

bool is_log_tag_valid(const char* tag) {
    return ComponentLogLevels::is_tag_valid(tag);
}
