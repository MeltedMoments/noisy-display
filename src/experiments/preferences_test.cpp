// preferences_test.cpp

#include <Arduino.h>
#include <Preferences.h>
#include "heartbeat.h"

constexpr bool RW_MODE = false;
constexpr bool RO_MODE = true;
constexpr char PREFERENCES_NAMESPACE[] = "TestPrefs";

Preferences preferences;

void read_preferences() {

    preferences.begin(PREFERENCES_NAMESPACE, RO_MODE);

    // Test for the existence of a special "already-initalised" key
    bool init_done = preferences.isKey("nvtInit");
    if (!init_done) {
        // special key doesn't exist, so initialise the namespace
        preferences.end();
        preferences.begin(PREFERENCES_NAMESPACE, RW_MODE);

        // Store the first-run settings
        preferences.putInt("counter", 0);
        preferences.putBool("nvtInit", true);

        // And reopen in read-only mode
        preferences.end();
        preferences.begin(PREFERENCES_NAMESPACE, RO_MODE);
    }

    // Read the counter, increment and write it back
    int counter = preferences.getInt("counter");
    counter++;
    Serial.printf("Counter: %d\r\n", counter);
    preferences.end();

    preferences.begin(PREFERENCES_NAMESPACE, RW_MODE);
    preferences.putInt("counter", counter);
    preferences.end();

}

void setup() {
  Serial.begin(115200);
  setup_heartbeat();
  delay(5000);
  read_preferences();
}
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
}