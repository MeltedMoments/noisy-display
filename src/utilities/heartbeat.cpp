// heartbeat.cpp
#include <Arduino.h>
#include "heartbeat.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "Heartbeat";    // Logging

static constexpr unsigned long HEARTBEAT_INTERVAL_MS = 1000;
static unsigned long last_heartbeat_time = 0;
static bool current_heartbeat_state = false;

void setup_heartbeat() {
    last_heartbeat_time = millis();
}

static bool update_heartbeat() {
    unsigned long now = millis();
    if (now - last_heartbeat_time < HEARTBEAT_INTERVAL_MS) {
        return false;
    }

    current_heartbeat_state = ! current_heartbeat_state;
    last_heartbeat_time = now;
    
    return true;
}

bool heartbeat_state() {
    return current_heartbeat_state;
}

void heartbeat() {
    if (update_heartbeat()) {
        log_debug(TAG, "Heartbeat");
    }
}
