// logger_native.cpp

#include <cstdarg>
#include <cstdio>
#include <mutex>
// #include <Arduino.h>

#include "logger.h"
#include "utilities/filename.h"

static char log_level_char(LogLevel level) {
    switch (level) {
        case LogLevel::NONE:    return 'X';
        case LogLevel::ERROR:   return 'E';
        case LogLevel::WARNING: return 'W';
        case LogLevel::INFO:    return 'I';
        case LogLevel::DEBUG:   return 'D';
        case LogLevel::VERBOSE: return 'V';
        case LogLevel::TRACE:   return 'T'; 
    };
    return '?';
}

static std::mutex log_output_mutex {};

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

    const char level_char = log_level_char(level);
    // const unsigned long now = millis();
    const char* filename = extract_filename(file);

    FILE* output = (level == LogLevel::ERROR ||
                    level == LogLevel::WARNING)
                    ? stderr 
                    : stdout;
    const std::lock_guard<std::mutex> lock(log_output_mutex);
    std::fprintf(
        output,
        // "[%8lu][%c][%s:%d] %s(): [%s] %s\n",
        // now,
        "[%c][%s:%d] %s(): [%s] %s\n",
        level_char,
        filename,
        line,
        function,
        tag,
        message
    );
}


    // Serial.printf(
    //     "[%8lu][%c][%s:%d] %s(): [%s] %s\n",
    //     now,
    //     level_char,
    //     filename,
    //     line,
    //     function,
    //     tag,
    //     message
    // );
