// logging_test.cpp

#define LOG_LOCAL_LEVEL ESP_LOG_VERBOSE

#include "heartbeat.h"
#include "utilities/logger_esp32.h"
#include "utilities/component_log_levels.h"

static constexpr char TAG[] = "LogTest";
static ComponentLogLevels components;

// -- Logging experiments
static void test_arduino_logging() {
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

static void test_homegrown_logging(LogLevel level, const char* name) {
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


static void logging_experiments() {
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


static void show_core_log_levels() {
    Serial.printf("ESP-IDF version: %d.%d\r\n",
        ESP_IDF_VERSION_MAJOR, 
        ESP_IDF_VERSION_MINOR
    );

    Serial.printf("CORE_DEBUG_LEVEL: %d\n", CORE_DEBUG_LEVEL);
    Serial.printf("LOG_LOCAL_LEVEL: %d\n", LOG_LOCAL_LEVEL);
    Serial.printf("CONFIG_LOG_DEFAULT_LEVEL: %d\n",
                CONFIG_LOG_DEFAULT_LEVEL);    
}


// -- Runtime filtering tests
static void emit_all_levels() {
    log_error  (TAG, "ERROR message");
    log_warning(TAG, "WARNING message");
    log_info   (TAG, "INFO message");
    log_debug  (TAG, "DEBUG message");
    log_verbose(TAG, "VERBOSE message");
    log_trace  (TAG, "TRACE message");
}


static void test_runtime_level(LogLevel level, const char* name) {
    Serial.printf("\n --- Runtime level: %s ---\n", name);
    set_log_level(level);
    emit_all_levels();
}


static void test_argument_evaluation() {
    // check that arguments not evaluated
    int counter = 0;
    set_log_level(LogLevel::INFO);
    log_debug(TAG, "Counter: %d", ++counter);
    Serial.printf(
        "DEBUG disabled: %s\n",
        counter == 0 ? "PASS" : "FAIL"
    );

    // check that arguments is evaluated
    set_log_level(LogLevel::DEBUG);
    log_debug(TAG, "Counter: %d", ++counter);
    Serial.printf(
        "DEBUG enabled: %s\n",
        counter == 1 ? "PASS" : "FAIL"
    );
}

static void test_component_storage() {
    Serial.println("Testing component storage");

    components.clear();

    bool inserted = components.put("Climate", LogLevel::DEBUG);

    LogLevel level = LogLevel::NONE;
    bool found = components.get("Climate", level);

    Serial.printf("Inserted: %s\n", inserted ? "yes" : "no");
    Serial.printf("Found: %s\n", found ? "yes" : "no");
    Serial.printf("Level: %d\n", static_cast<int>(level));
    Serial.printf("Size: %u\n", 
        static_cast<unsigned>(components.size()));

    components.remove("Climate");

    Serial.printf("Empty: %s\n",
        components.is_empty() ? "yes" : "no");
}

void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    delay(5000);

    show_core_log_levels();

    setup_logging();
    test_runtime_level(LogLevel::NONE,    "NONE");
    test_runtime_level(LogLevel::ERROR,   "ERROR");
    test_runtime_level(LogLevel::WARNING, "WARNING");
    test_runtime_level(LogLevel::INFO,    "INFO");
    test_runtime_level(LogLevel::DEBUG,   "DEBUG");
    test_runtime_level(LogLevel::VERBOSE, "VERBOSE");
    test_runtime_level(LogLevel::TRACE,   "TRACE");

    // Check reducing verbosity works
    test_runtime_level(LogLevel::WARNING, "WARNING");
    test_runtime_level(LogLevel::NONE,    "NONE");

    test_argument_evaluation();

    test_component_storage();
}
 
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}


void loop() {
    heartbeat();
}