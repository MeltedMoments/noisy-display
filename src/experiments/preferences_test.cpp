// preferences_test.cpp

#include <Arduino.h>
#include <Preferences.h>
#include "heartbeat.h"

constexpr bool RW_MODE = false;
constexpr bool RO_MODE = true;
constexpr char PREFERENCES_NAMESPACE[] = "TestPrefs";

Preferences preferences;

void delete_preferences() {
    
}

void increment_boot_counter() {
    if (!preferences.begin(PREFERENCES_NAMESPACE, RW_MODE)) {
        Serial.println("Failed to open preferences");
        return;
    }

    // Test for the existence of a special "already-initalised" key
    bool init_done = preferences.isKey("nvtInit");
    if (!init_done) {
        // special key doesn't exist, so initialise the namespace
        preferences.putBool("nvtInit", true);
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

void setup() {
  Serial.begin(115200);
  setup_heartbeat();
  delay(5000);
  increment_boot_counter();
}
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
}