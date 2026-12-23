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
    // printf("marker size %lu\n", marker_size);
    // if buffer is not large enough, leave the string alone
    if (marker_size > capacity) {
        return;
    }
    // copy the truncated string to the message
    memcpy(buffer + (capacity - marker_size), TRUNCATED, marker_size);
}

void format_log_message(
    char* buffer,
    std::size_t capacity,
    const char* format,
    va_list args
) {
    const int written = vsnprintf(buffer, capacity, format, args);
    // printf("Written: %d capacity %lu\n", written, capacity);
    if (written < 0) {
        // formatting error, place 'Format error' in buffer
        printf("not enough space\n");
        return;
    } 
    
    if (written  >= capacity) {
        // printf("not enough space\n");
        // message was truncated, place '...[truncated]' at end of buffer
        truncate_message(buffer, capacity);
    } else {
        // message fits in buffer, do nothing
    }
}