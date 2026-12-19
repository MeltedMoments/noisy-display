// logging_test.cpp

#define LOG_LOCAL_LEVEL ESP_LOG_VERBOSE

#include <Arduino.h>
#include <esp_log.h>
#include "heartbeat.h"

static constexpr char TAG[] = "LogTest";


void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    delay(5000);

    Serial.printf("ESP-IDF version: %d.%d\r\n",
        ESP_IDF_VERSION_MAJOR, 
        ESP_IDF_VERSION_MINOR
    );

    Serial.printf("CORE_DEBUG_LEVEL: %d\n", CORE_DEBUG_LEVEL);
    Serial.printf("LOG_LOCAL_LEVEL: %d\n", LOG_LOCAL_LEVEL);
    Serial.printf("CONFIG_LOG_DEFAULT_LEVEL: %d\n",
                CONFIG_LOG_DEFAULT_LEVEL);    

    esp_log_level_set(TAG, ESP_LOG_NONE);
    Serial.printf("Runtime log level: %d\n",
              esp_log_level_get(TAG));
    // esp_log_level_set(TAG, ESP_LOG_VERBOSE);

    ESP_LOGE(TAG, "ESP-IDF Error message");
    ESP_LOGW(TAG, "ESP-IDF Warning message");
    ESP_LOGI(TAG, "ESP-IDF Info message");
    ESP_LOGD(TAG, "ESP-IDF Debug message");
    ESP_LOGV(TAG, "ESP-IDF Verbose message");

    log_e("Arduino Error message");
    log_w("Arduino Warning message");
    log_i("Arduino Info message");
    log_d("Arduino Debug message");
    log_v("Arduino Verbose message");
}
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
}