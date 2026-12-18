// preferences_test.cpp

#include <Arduino.h>
#include <Preferences.h>
#include "heartbeat.h"

constexpr bool RW_MODE = false;
constexpr bool RO_MODE = true;
constexpr char PREFERENCES_NAMESPACE[] = "TestPrefs";

Preferences preferences;

bool open_preferences() {
    if (!preferences.begin(PREFERENCES_NAMESPACE, RW_MODE)) {
        Serial.println("Failed to open preferences");
        return false;
    }
    return true;
}


void clear_preferences() {
    if (!open_preferences()) {
        return;
    }
    
    if (! preferences.clear()) {
        Serial.println("Failed to clear the preferences");
    }
    
    Serial.println("Preferences cleared");
    preferences.end();
}


void increment_boot_counter() {
    if (!open_preferences()) {
        return;
    }

    // Read the counter, increment and write it back
    int counter = preferences.getInt("counter", 0);
    counter++;

    if (preferences.putInt("counter", counter) == 0) {
        Serial.println("Failed to store counter");
    } else {
        Serial.printf("Boot counter: %d\r\n", counter);
    }
    
    preferences.end();
}

void store_settings() {
    if (!open_preferences()) {
        return;
    }

    preferences.putUInt("sampleInterval", 15);
    preferences.putBool("ledEnabled", true);
    preferences.putString("boardName", "Swift");
    Serial.println("Preferences stored");
    
    preferences.end();
}

void read_settings() {
    if (!open_preferences()) {
        return;
    }

    uint32_t sample_interval = preferences.getUInt("sampleInterval");
    bool enabled = preferences.getBool("ledEnabled");
    String board_name = preferences.getString("boardName");
    Serial.printf("Preferences: Interval %ld  Board: %s\r\n",
        sample_interval,
        // enabled ? "true" : "false",
        board_name
    );
    
    preferences.end();
}

void setup() {
  Serial.begin(115200);
  setup_heartbeat();
  delay(5000);
//   clear_preferences();
//   increment_boot_counter();
    read_settings();
}
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
}