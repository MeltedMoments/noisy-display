// time_service.cpp

#include <Arduino.h>
#include <time.h>
#include "time_service.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "NetworkTime";    // Logging

void setup_time(const char* timezone) {
    configTzTime(timezone, "pool.ntp.org", "time.google.com");
    log_info(TAG, "Network time configured");
}

bool is_time_valid() {
    // simple sanity check: 1/1/2024
    constexpr time_t MIN_VALID_TIME = 1704067200;    
    return time(nullptr) >= MIN_VALID_TIME;
}

std::string format_time(time_t the_time, const char* format) {
    struct tm timeinfo;
    localtime_r(&the_time, &timeinfo);

    char buffer[32];

    strftime(
        buffer,
        sizeof(buffer),
        format,
        &timeinfo
    );
    return buffer;
}
