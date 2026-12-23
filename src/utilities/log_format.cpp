// log_format.cpp

#include <cstdio>
#include <cstring>
#include "log_format.h"

static void truncate_message(
    char* buffer,
    std::size_t capacity
) {
    const char TRUNCATED[] = "...[truncated]";
    
    const std::size_t trunc_len = sizeof(TRUNCATED);
    printf("truncated-length %lu\n", trunc_len);
    // if buffer is not large enough, leave the string alone
    if (trunc_len >= capacity) {
        return;
    }
    // copy the truncated string to the message
    memcpy(buffer + (capacity - trunc_len), TRUNCATED, trunc_len);
    // memcpy(buffer + (capacity - trunc_len) + 1, TRUNCATED, trunc_len);
    // memcpy(buffer + (sizeof(buffer) - trunc_len))
}

void format_log_message(
    char* buffer,
    std::size_t capacity,
    const char* format,
    va_list args
) {
    const int written = vsnprintf(buffer, capacity, format, args);
    printf("Written: %d capacity %lu\n", written, capacity);
    if (written < 0) {
        // formatting error, place 'Format error' in buffer
        printf("not enough space\n");
        return;
    } 
    
    if (written  >= capacity) {
        printf("not enough space\n");
        // message was truncated, place '...[truncated]' at end of buffer
        truncate_message(buffer, capacity);
    } else {
        // message fits in buffer, do nothing
    }
}