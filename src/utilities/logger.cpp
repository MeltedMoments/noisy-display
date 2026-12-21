// logger.cpp

// #include <Arduino.h>  // temp

#include <atomic>
#include <array>
#include <cstring>
#include "logger.h"

static std::atomic<LogLevel> current_log_level = DEFAULT_LOG_LEVEL;
static constexpr std::size_t MAX_COMPONENTS = 16;
static constexpr std::size_t MAX_TAG_LENGTH = 24;

// Component override (note we own a copy of the tag)
struct ComponentLogLevel {
    char tag[MAX_TAG_LENGTH + 1];
    LogLevel level;
    bool in_use;
};

// Internally maintained fixed-capacity storage of component overrides
static std::array<ComponentLogLevel, MAX_COMPONENTS> component_levels {};

//--------------------------------
// Component override (could/should be static if not moved)
//--------------------------------
// Maximum number of overrides
std::size_t capacity() {
    // return MAX_COMPONENTS;
    return component_levels.size();
}

// Number of occupied entries
std::size_t size() {
    std::size_t count = 0;
    for (std::size_t i = 0; i < capacity(); i++) {
        if (component_levels[i].in_use) {
            count++;
        }
    }
    return count;
}

// Whether there are any overrides
bool is_empty() {
    return size() == 0;
}


// Find the first empty slot
static bool empty_index(std::size_t& index) {
    for (std::size_t i = 0; i < capacity(); i++) {
        if ( !component_levels[i].in_use) {
            index = i;
            return true;
        }
    }
    return false;
}

static void dump(ComponentLogLevel component) {
    printf("Tag: %s Level: %d, Used: %d\n", 
        component.tag,
        component.level,
        component.in_use
    );
}

// Search for an existing tag, return true if found and the index
bool tag_index(const char* tag, std::size_t& index) {
    if (is_empty()) {
        return false;
    }

    // Note: We want the index, so an iterator is not useful
    for (std::size_t i = 0; i < capacity(); i++) {
        // dump(component_levels[i]);
        if (component_levels[i].in_use 
          && strcmp(component_levels[i].tag, tag) == 0) {
            index = i;
            return true;
        }
    }
    return false;
}


static bool add(const char* tag, LogLevel level) {
    // new component
    ComponentLogLevel component {};
    strcpy(component.tag, tag);      
    component.level = level;
    component.in_use = true;

    // Look for the first empty slot
    std::size_t index {};
    if (empty_index(index)) {
        component_levels.at(index) = component;
        return true;
    }

    return false;
}

bool put(const char* tag, LogLevel level) {
    // Does the tag already exist? then reuse it
    std::size_t index {};
    if (tag_index(tag, index)) {
        // found
        component_levels[index].level = level;
        component_levels[index].in_use = true;
        return true;
    }

    // if it doesn't exist, and there's space, create a new entry
    if (size() < capacity()) {
        if (add(tag, level)) {
            return true;
        } 
        // Error msg: couldn't add new tag
        return false;
    }
    
    // Error msg: no more entries available
    return false;
}


// Return the log level of a tag, or false if it doesn't exist
bool log_level(const char* tag, LogLevel& level) {
    std::size_t index {};
    if (tag_index(tag, index)) {
        // found it, and in-use
        if (component_levels[index].in_use) {
            level = component_levels[index].level;
            return true;
        } 
        // found it, but not in-use
        return false;
    }

    // Tag not found
    return false;
}

// Mark an entry as unused
bool remove_tag(const char* tag) {
    std::size_t index {};
    if (tag_index(tag, index)) {
        component_levels[index].in_use = false;
        return true;
    }
    // Couldn't find the tag
    return false;
}


// Mark all entries as unused
void reset_all() {
    for (std::size_t i = 0; i < capacity(); i++) {
        component_levels[i].in_use = false;
    }
}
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
    return put(tag, level);
}

// Returns the override, or the default if none exists
LogLevel get_log_level(const char *tag) {
    std::size_t index {};
    if (tag_index(tag, index)) {
        return component_levels[index].level;
    }

    return get_log_level();
}

// Filters using the effective level
bool is_log_enabled(const char *tag, LogLevel level) {
    std::size_t index {};
    // printf("Looking for %s, level %d\n", tag, level);
    if (tag_index(tag, index)) {
        // printf("Found? index: %d", index);
        // found, now check the level
        // std::size_t level = component_levels[index].level;
        LogLevel tag_level = get_log_level(tag);
        // printf("checking %s level %d, tag_level %d\n", tag, level, tag_level);
        if (tag_level > LogLevel::NONE
            && level <= tag_level) {
                return true;
        }    
    }
    return false;
}

//     return level > LogLevel::NONE 
//         && level <= get_log_level();
// }

// Renove an override
bool reset_log_level(const char *tag) {
    return false;
}

// Removes all overrides 
void reset_component_log_levels() {
    reset_all();
}

