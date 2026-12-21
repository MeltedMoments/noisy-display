// logger.cpp

#include <atomic>
#include <array>
#include <cstring>
// #include "logger.h"
#include "component_log_levels.h"

static std::atomic<LogLevel> current_log_level = DEFAULT_LOG_LEVEL;
static ComponentLogLevels component_levels;

// static constexpr std::size_t MAX_COMPONENTS = 16;
// static constexpr std::size_t MAX_TAG_LENGTH = 24;

// // Component override (note we own a copy of the tag)
// struct ComponentLogLevel {
//     char tag[MAX_TAG_LENGTH + 1];
//     LogLevel level;
//     bool in_use;
// };

// // Internally maintained fixed-capacity storage of component overrides
// static std::array<ComponentLogLevel, MAX_COMPONENTS> component_levels {};

// //--------------------------------
// // Component override (could/should be static if not moved)
// //--------------------------------
// // Maximum number of overrides
// std::size_t capacity() {
//     return component_levels.size();
// }

// // Number of occupied entries
// std::size_t size() {
//     std::size_t count = 0;
//     for (std::size_t i = 0; i < capacity(); i++) {
//         if (component_levels[i].in_use) {
//             count++;
//         }
//     }
//     return count;
// }

// // Whether there are any overrides
// bool is_empty() {
//     return size() == 0;
// }

// // Find the first empty slot
// static bool empty_index(std::size_t& index) {
//     for (std::size_t i = 0; i < capacity(); i++) {
//         if ( !component_levels[i].in_use) {
//             index = i;
//             return true;
//         }
//     }
//     return false;
// }

// // static void dump(ComponentLogLevel component) {
// //     printf("Tag: %s Level: %u, Used: %d\n", 
// //         component.tag,
// //         component.level,
// //         component.in_use
// //     );
// // }

// // Search for an existing tag, return true if found and the index
// bool tag_index(const char* tag, std::size_t& index) {
//     for (std::size_t i = 0; i < capacity(); i++) {
//         if (component_levels[i].in_use 
//           && strcmp(component_levels[i].tag, tag) == 0) {
//             index = i;
//             return true;
//         }
//     }
//     return false;
// }

// static bool is_tag_valid(const char* tag) {
//     return (tag != nullptr
//         && strlen(tag) > 0
//         && strlen(tag) <= MAX_TAG_LENGTH
//     );
// }

// static bool add(const char* tag, LogLevel level) {
//     // Look for the first empty slot
//     std::size_t index {};
//     if (! empty_index(index)) {
//         return false;
//     }

//     // new component
//     ComponentLogLevel component {};
//     strcpy(component.tag, tag);      
//     component.level = level;
//     component.in_use = true;

//     component_levels.at(index) = component;
//     return true;
// }

// bool put(const char* tag, LogLevel level) {
//     // Does the tag already exist? then reuse it
//     std::size_t index {};
//     if (tag_index(tag, index)) {
//         component_levels[index].level = level;
//         return true;
//     }

//     // otherwise create a new entry
//     return add(tag, level);
// }


// // Return the log level of a tag, or false if it doesn't exist
// bool log_level(const char* tag, LogLevel& level) {
//     std::size_t index {};
//     if (tag_index(tag, index)) {
//         level = component_levels[index].level;
//         return true;
//     }
//     // Tag not found
//     return false;
// }

// // Mark an entry as unused
// bool remove_tag(const char* tag) {
//     std::size_t index {};
//     if (tag_index(tag, index)) {
//         component_levels[index].in_use = false;
//         return true;
//     }
//     // Couldn't find the tag
//     return false;
// }


// // Mark all entries as unused
// void reset_all() {
//     for (std::size_t i = 0; i < capacity(); i++) {
//         component_levels[i].in_use = false;
//     }
// }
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
    // std::size_t index {};
    // if (tag_index(tag, index)) {
    //     return component_levels[index].level;
    // }

    return get_log_level();
}
// // Returns the override, or the default if none exists
// LogLevel get_log_level(const char *tag) {
//     std::size_t index {};
//     if (tag_index(tag, index)) {
//         return component_levels[index].level;
//     }

//     return get_log_level();
// }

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

// // Renove an override
// bool reset_log_level(const char *tag) {
//     return remove_tag(tag);
// }

// // Removes all overrides 
// void reset_component_log_levels() {
//     reset_all();
// }

