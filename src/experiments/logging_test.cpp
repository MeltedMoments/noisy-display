// logging_test.cpp

#define LOG_LOCAL_LEVEL ESP_LOG_VERBOSE

#include "heartbeat.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "LogTest";

// -- Logging experiments
void test_arduino_logging() {
    esp_log_level_set(TAG, ESP_LOG_NONE);
    Serial.printf("Runtime log level: %d\n",
              esp_log_level_get(TAG));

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

void test_homegrown_logging(LogLevel level, const char* name) {
    set_log_level(level);
    Serial.printf("Runtime log level (%s): %d\n",
                name,
                get_log_level());

    log_error  (TAG, "Homegrown Error message");
    log_warning(TAG, "Homegrown Warning message");
    log_info   (TAG, "Homegrown Info message");
    log_debug  (TAG, "Homegrown Debug message");
    log_verbose(TAG, "Homegrown Verbose message");
    log_trace  (TAG, "Homegrown Trace message");
}


void logging_experiments() {
    // test_arduino_logging();
    test_homegrown_logging(LogLevel::TRACE, "trace");
    test_homegrown_logging(LogLevel::INFO, "info");
    test_homegrown_logging(LogLevel::NONE, "none");

    test_homegrown_logging(LogLevel::DEBUG, "debug");

    // check that arguments not evaluated
    int counter = 0;
    set_log_level(LogLevel::INFO);
    log_debug(TAG, "Counter: %d", ++counter);
    Serial.printf("Counter is %d\n", counter);

    // check that arguments is evaluated
    set_log_level(LogLevel::DEBUG);
    log_debug(TAG, "Counter: %d", ++counter);
    Serial.printf("Counter is %d\n", counter);
}


void show_core_log_levels() {
    Serial.printf("ESP-IDF version: %d.%d\r\n",
        ESP_IDF_VERSION_MAJOR, 
        ESP_IDF_VERSION_MINOR
    );

    Serial.printf("CORE_DEBUG_LEVEL: %d\n", CORE_DEBUG_LEVEL);
    Serial.printf("LOG_LOCAL_LEVEL: %d\n", LOG_LOCAL_LEVEL);
    Serial.printf("CONFIG_LOG_DEFAULT_LEVEL: %d\n",
                CONFIG_LOG_DEFAULT_LEVEL);    
}


void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    delay(5000);
}
 
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
}