// logger_esp32.cpp

#include <cstdarg>
#include <cstdio>
#include "logger_esp32.h"

static char log_level_char(LogLevel level) {
    switch (level) {
        case LogLevel::NONE:    return 'X';
        case LogLevel::ERROR:   return 'E';
        case LogLevel::WARNING: return 'W';
        case LogLevel::INFO:    return 'I';
        case LogLevel::DEBUG:   return 'D';
        case LogLevel::VERBOSE: return 'V';
        case LogLevel::TRACE:    return 'T'; 
    };
    return '?';
}

// Custom backend 
void log_message(
    LogLevel level,
    const char* tag,
    const char* file,
    int line,
    const char* function,
    const char* format,
    ...
) {
    char message[256];

    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    Serial.printf(
        "[%8lu][%c][%s:%d] %s(): [%s] %s\n",
        millis(),
        log_level_char(level),
        file,
        line,
        function,
        tag,
        message
    );
}
