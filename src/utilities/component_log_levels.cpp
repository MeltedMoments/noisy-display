// component_log_levels.cpp

#include "component_log_levels.h"

//--------------------------------
// Component override (could/should be static if not moved)
//--------------------------------
// Maximum number of overrides
std::size_t ComponentLogLevels::capacity() const {
    return component_levels.size();
}

// Number of occupied entries
std::size_t ComponentLogLevels::size() const {
    std::size_t count = 0;

    const std::lock_guard<std::mutex> lock(component_mutex);
    for (std::size_t i = 0; i < capacity(); i++) {
        if (component_levels[i].in_use) {
            count++;
        }
    }
    return count;
}

// Whether there are any overrides
bool ComponentLogLevels::is_empty() const {
    return size() == 0;
}

// Reuse an existing tag, or create a new one
bool ComponentLogLevels::put(const char* tag, LogLevel level) {
    const std::lock_guard<std::mutex> lock(component_mutex);

    // Does the tag already exist? then reuse it
    std::size_t index {};
    if (tag_index(tag, index)) {
        component_levels[index].level = level;
        return true;
    }

    // otherwise create a new entry
    return add(tag, level);
}

// Return the log level of a tag, or false if it doesn't exist
bool ComponentLogLevels::get(const char* tag, LogLevel& level) const {
    std::size_t index {};

    const std::lock_guard<std::mutex> lock(component_mutex);
    if (tag_index(tag, index)) {
        level = component_levels[index].level;
        return true;
    }
    // Tag not found
    return false;
}

// Mark an entry as unused
bool ComponentLogLevels::remove(const char* tag) {
    std::size_t index {};

    const std::lock_guard<std::mutex> lock(component_mutex);
    if (tag_index(tag, index)) {
        component_levels[index].in_use = false;
        return true;
    }
    // Couldn't find the tag
    return false;
}

// Mark all entries as unused
void ComponentLogLevels::clear() {
    const std::lock_guard<std::mutex> lock(component_mutex);
    for (std::size_t i = 0; i < capacity(); i++) {
        component_levels[i].in_use = false;
    }
}

// Find the first empty slot
// Caller must hold component_mutex.    
bool ComponentLogLevels::empty_index(std::size_t& index) const {
    for (std::size_t i = 0; i < capacity(); i++) {
        if ( !component_levels[i].in_use) {
            index = i;
            return true;
        }
    }
    return false;
}

// Search for an existing tag, return true if found and the index
// Caller must hold component_mutex.    
bool ComponentLogLevels::tag_index(const char* tag, std::size_t& index) const {
    if (! is_tag_valid(tag)) {
        return false;
    }

    for (std::size_t i = 0; i < capacity(); i++) {
        if (component_levels[i].in_use 
          && strcmp(component_levels[i].tag, tag) == 0) {
            index = i;
            return true;
        }
    }
    return false;
}

// Check the validity of the tag name
bool ComponentLogLevels::is_tag_valid(const char* tag) const {
    return (tag != nullptr
        && tag[0] != '\0'
        && std::strlen(tag) <= MAX_TAG_LENGTH
    );
}

// Add a new entry to the array
// Caller must hold component_mutex.    
bool ComponentLogLevels::add(const char* tag, LogLevel level) {
    // Look for the first empty slot
    std::size_t index {};
    if (! empty_index(index)) {
        return false;
    }

    // add new component if the tag is valid
    if (! is_tag_valid(tag)) {
        return false;
    }

    ComponentLogLevel component {};
    strcpy(component.tag, tag);      
    component.level = level;
    component.in_use = true;
    component_levels.at(index) = component;
    return true;
}
