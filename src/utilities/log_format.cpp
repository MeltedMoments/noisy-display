// log_format.cpp

#include <cstdio>
#include <cstring>
#include "log_format.h"

static void truncate_message(
    char* buffer,
    std::size_t capacity
) {
    const char TRUNCATED[] = "...[truncated]";
    
    const std::size_t marker_size = sizeof(TRUNCATED);
    // if buffer is not large enough, leave the string alone
    if (marker_size > capacity) {
        return;
    }
    // copy the "truncated" string to the message
    memcpy(buffer + (capacity - marker_size), TRUNCATED, marker_size);
}

void format_log_message(
    char* buffer,
    std::size_t capacity,
    const char* format,
    va_list args
) {
    const int written = vsnprintf(buffer, capacity, format, args);
    // formatting error? place 'Format error' in buffer
    if (written < 0) {
        std::snprintf(buffer, capacity, "%s", "[format error]");
        return;
    } 
    
    // message truncated? place '...[truncated]' at end of buffer
    if (static_cast<std::size_t>(written) >= capacity) {
        truncate_message(buffer, capacity);
    }

    // message fits in buffer, do nothing
}