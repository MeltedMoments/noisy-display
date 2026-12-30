// log_format.h
#pragma once

#include <cstdarg>
#include <cstddef>

void format_log_message(
    char* buffer,
    std::size_t capacity,
    const char* format,
    va_list args
);