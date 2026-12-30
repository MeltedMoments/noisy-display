// logging_test.cpp

#define LOG_LOCAL_LEVEL ESP_LOG_VERBOSE

#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "utilities/heartbeat.h"
#include "utilities/logger.h"
#include "utilities/component_log_levels.h"

static constexpr char TAG[] = "LogTest";
static ComponentLogLevels components;

static constexpr std::size_t ITERATIONS = 10000;
static std::atomic<bool> start_test {false};
static std::atomic<bool> writer_done {false};
static std::atomic<bool> reader_done {false};
static bool writer_ok = true;
static bool reader_ok = true;
 
struct ComponentTaskParams {
    const char* tag;
    bool ok;
    std::atomic<bool> done;
};

static ComponentTaskParams first_params {
    "Component0", true, {false}
};

static ComponentTaskParams second_params {
    "Component1", true, {false}
};

static constexpr int MESSAGE_COUNT = 100;

struct LogTaskParams {
    const char* tag;
    std::atomic<bool> done;
};

static LogTaskParams task_a {"TaskA", false};
static LogTaskParams task_b {"TaskB", false};

// Helpers
static int tag_counter = 0;
static int argument_counter = 0;
static int tag_evaluations = 0;

static const char* get_test_tag() {
    ++tag_evaluations;
    return "Climate";
}

static const char* get_compiletest_tag() {
    ++tag_counter;
    return "CompileTest";
}

static int get_test_argument() {
    return ++argument_counter;
}

static void reset_counters() {
    tag_counter = 0;
    argument_counter = 0;
}

static void emit_counted_messages() {
    log_error  (get_compiletest_tag(), "Error: %d", get_test_argument());
    log_warning(get_compiletest_tag(), "Warning: %d", get_test_argument());
    log_info   (get_compiletest_tag(), "Info: %d", get_test_argument());
    log_debug  (get_compiletest_tag(), "Debug: %d", get_test_argument());
    log_verbose(get_compiletest_tag(), "Verbose: %d", get_test_argument());
    log_trace  (get_compiletest_tag(), "Trace: %d", get_test_argument());
}

static bool check_counters(
    int expected_tags,
    int expected_arguments
) {
    Serial.printf(
        "Tags: %d (expected %d)\n",
        tag_counter, expected_tags
    );

    Serial.printf(
        "Arguments: %d (expected %d)\n",
        argument_counter, expected_arguments
    );

    return tag_counter == expected_tags &&
           argument_counter == expected_arguments;
}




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
    Serial.printf("APP_LOG_LEVEL: %d\n", APP_LOG_LEVEL);
    Serial.printf("LOG_LOCAL_LEVEL: %d\n", LOG_LOCAL_LEVEL);
    Serial.printf("CONFIG_LOG_DEFAULT_LEVEL: %d\n",
                CONFIG_LOG_DEFAULT_LEVEL);    
}


// -- Runtime filtering tests
static void emit_all_levels(const char* tag) {
    log_error  (tag, "ERROR message");
    log_warning(tag, "WARNING message");
    log_info   (tag, "INFO message");
    log_debug  (tag, "DEBUG message");
    log_verbose(tag, "VERBOSE message");
    log_trace  (tag, "TRACE message");
}


static void test_runtime_level(LogLevel level, const char* name) {
    Serial.printf("\n --- Runtime level: %s ---\n", name);
    set_log_level(level);
    emit_all_levels(TAG);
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

//--------------------------------
// component-level filtering
//--------------------------------
static void test_component_output(const char* tag) {
    Serial.printf(
        "\n--- %s (effective level: %d) ---\n",
        tag,
        static_cast<int>(get_log_level(tag))
    );

    emit_all_levels(tag);
}

static void test_component_overrides() {
    Serial.println("\n=== Component overrides ===");

    setup_logging(LogLevel::INFO);

    set_log_level("Climate", LogLevel::TRACE);
    set_log_level("Storage", LogLevel::WARNING);
    set_log_level("Heartbeat", LogLevel::NONE);

    test_component_output("Climate");
    test_component_output("Storage");
    test_component_output("Heartbeat");
    test_component_output("WiFi");
}

static void test_default_level_change() {
    Serial.println("\n=== Default level change ===");

    setup_logging(LogLevel::INFO);

    set_log_level("Climate", LogLevel::DEBUG);
    set_log_level("Storage", LogLevel::ERROR);

    Serial.println("\nBefore default change");

    test_component_output("Climate");
    test_component_output("Storage");
    test_component_output("WiFi");

    set_log_level(LogLevel::VERBOSE);

    Serial.println("\nAfter default change");

    test_component_output("Climate");
    test_component_output("Storage");
    test_component_output("WiFi");
}

static void test_component_level_changes() {
    Serial.println("\n=== Component level changes ===");

    setup_logging(LogLevel::INFO);

    const LogLevel levels[] = {
        LogLevel::NONE,
        LogLevel::ERROR,
        LogLevel::WARNING,
        LogLevel::INFO,
        LogLevel::DEBUG,
        LogLevel::VERBOSE,
        LogLevel::TRACE,
        LogLevel::WARNING,
        LogLevel::NONE
    };

    for (LogLevel level : levels) {
        if (!set_log_level("Climate", level)) {
            Serial.println("Failed to set component level");
            return;
        }

        test_component_output("Climate");
    }

    test_component_output("WiFi");
}

static void test_component_resets() {
    Serial.println("\n=== Component resets ===");

    setup_logging(LogLevel::WARNING);

    set_log_level("Climate", LogLevel::TRACE);
    set_log_level("Storage", LogLevel::NONE);

    Serial.println("\nBefore reset");

    test_component_output("Climate");
    test_component_output("Storage");

    reset_log_level("Climate");

    Serial.println("\nAfter individual reset");

    test_component_output("Climate");
    test_component_output("Storage");

    reset_component_log_levels();

    Serial.println("\nAfter reset all");

    test_component_output("Climate");
    test_component_output("Storage");
}

static void test_logger_reinitialisation() {
    Serial.println("\n=== Logger reinitialisation ===");

    setup_logging(LogLevel::INFO);

    set_log_level("Climate", LogLevel::TRACE);
    set_log_level("Storage", LogLevel::NONE);

    setup_logging(LogLevel::DEBUG);

    test_component_output("Climate");
    test_component_output("Storage");
    test_component_output("WiFi");
}

static void test_suppressed_arguments() {
    Serial.println("\n=== Suppressed argument evaluation ===");

    setup_logging(LogLevel::INFO);

    set_log_level("Climate", LogLevel::DEBUG);
    set_log_level("Heartbeat", LogLevel::NONE);

    int counter = 0;

    // Suppressed by inherited level
    log_debug("Storage", "Counter: %d", ++counter);

    // Enabled by component override
    log_debug("Climate", "Counter: %d", ++counter);

    // Suppressed by component override
    log_error("Heartbeat", "Counter: %d", ++counter);

    // Above component override
    log_verbose("Climate", "Counter: %d", ++counter);

    // Enabled by inherited level
    log_info("Storage", "Counter: %d", ++counter);

    Serial.printf("Counter: %d (expected 2)\n", counter);
    Serial.printf("Result: %s\n",
        counter == 2 ? "PASS" : "FAIL");
}

static void test_single_tag_evaluation() {
    Serial.println("\n=== Single tag evaluation ===");

    setup_logging(LogLevel::INFO);
    set_log_level("Climate", LogLevel::DEBUG);

    tag_evaluations = 0;

    log_debug(get_test_tag(), "Enabled message");

    bool enabled_ok = (tag_evaluations == 1);

    Serial.printf("Enabled evaluations: %d\n",
        tag_evaluations);

    tag_evaluations = 0;

    log_verbose(get_test_tag(), "Suppressed message");

    bool suppressed_ok = (tag_evaluations == 1);

    Serial.printf("Suppressed evaluations: %d\n",
        tag_evaluations);

    Serial.printf("Result: %s\n",
        enabled_ok && suppressed_ok ? "PASS" : "FAIL");
}

//--------------------------------
// thread safety helpers
//--------------------------------
static void writer_task(void* parameter) {
    while (!start_test.load()) {
        vTaskDelay(1);
    }

    for (std::size_t i = 0; i < ITERATIONS; i++) {
        LogLevel level = (i % 2 == 0)
            ? LogLevel::INFO
            : LogLevel::DEBUG;

        if (!components.put("Climate", level)) {
            writer_ok = false;
            break;
        }

        if (i % 100 == 0) {
            vTaskDelay(1);
        }
    }

    writer_done.store(true);
    vTaskDelete(nullptr);
}

static void reader_task(void* parameter) {
    while (!start_test.load()) {
        vTaskDelay(1);
    }

    for (std::size_t i = 0; i < ITERATIONS; i++) {
        LogLevel level = LogLevel::NONE;

        if (!components.get("Climate", level)) {
            reader_ok = false;
            break;
        }

        if (level != LogLevel::INFO &&
            level != LogLevel::DEBUG) {
            reader_ok = false;
            break;
        }

        if (i % 100 == 0) {
            vTaskDelay(1);
        }
    }

    reader_done.store(true);
    vTaskDelete(nullptr);
}

static void remove_insert_task(void* parameter) {
    auto* params =
        static_cast<ComponentTaskParams*>(parameter);

    while (!start_test.load()) {
        vTaskDelay(1);
    }

    for (std::size_t i = 0; i < ITERATIONS; i++) {
        if (!components.remove(params->tag)) {
            params->ok = false;
            break;
        }

        if (!components.put(params->tag, LogLevel::DEBUG)) {
            params->ok = false;
            break;
        }

        if (i % 100 == 0) {
            vTaskDelay(1);
        }
    }

    params->done.store(true);
    vTaskDelete(nullptr);
}

static void insert_task(void* parameter) {
    auto* params =
        static_cast<ComponentTaskParams*>(parameter);

    while (!start_test.load()) {
        vTaskDelay(1);
    }

    for (std::size_t i = 0; i < ITERATIONS; i++) {
        if (!components.put(params->tag, LogLevel::VERBOSE)) {
            params->ok = false;
            break;
        }

        if (i % 100 == 0) {
            vTaskDelay(1);
        }
    }

    params->done.store(true);
    vTaskDelete(nullptr);
}

static bool run_component_tasks(TaskFunction_t task) {
    start_test.store(false);

    first_params.ok = true;
    first_params.done.store(false);

    second_params.ok = true;
    second_params.done.store(false);

    TaskHandle_t first_handle = nullptr;
    TaskHandle_t second_handle = nullptr;

    BaseType_t first_created = xTaskCreatePinnedToCore(
        task,
        "ComponentTask0",
        4096,
        &first_params,
        1,
        &first_handle,
        0
    );

    BaseType_t second_created = xTaskCreatePinnedToCore(
        task,
        "ComponentTask1",
        4096,
        &second_params,
        1,
        &second_handle,
        1
    );

    if (first_created != pdPASS ||
        second_created != pdPASS) {

        if (first_created == pdPASS) {
            vTaskDelete(first_handle);
        }

        if (second_created == pdPASS) {
            vTaskDelete(second_handle);
        }

        Serial.println("Task creation failed");
        return false;
    }

    start_test.store(true);

    while (!first_params.done.load() ||
           !second_params.done.load()) {
        vTaskDelay(1);
    }

    return first_params.ok && second_params.ok;
}
//--------------------------------
// thread safety tests
//--------------------------------
static void test_concurrent_read_write() {
    components.clear();

    if (!components.put("Climate", LogLevel::INFO)) {
        Serial.println("Initial insertion failed");
        return;
    }

    start_test.store(false);
    writer_done.store(false);
    reader_done.store(false);
    writer_ok = true;
    reader_ok = true;

    TaskHandle_t writer_handle = nullptr;
    TaskHandle_t reader_handle = nullptr;

    BaseType_t writer_created = xTaskCreatePinnedToCore(
        writer_task,
        "LogWriter",
        4096,
        nullptr,
        1,
        &writer_handle,
        0
    );

    BaseType_t reader_created = xTaskCreatePinnedToCore(
        reader_task,
        "LogReader",
        4096,
        nullptr,
        1,
        &reader_handle,
        1
    );

    if (writer_created != pdPASS ||
        reader_created != pdPASS) {

        if (writer_created == pdPASS) {
            vTaskDelete(writer_handle);
        }

        if (reader_created == pdPASS) {
            vTaskDelete(reader_handle);
        }

        Serial.println("Task creation failed");
        return;
    }

    start_test.store(true);

    while (!writer_done.load() || !reader_done.load()) {
        vTaskDelay(1);
    }

    Serial.printf("Writer: %s\n", writer_ok ? "PASS" : "FAIL");
    Serial.printf("Reader: %s\n", reader_ok ? "PASS" : "FAIL");
    Serial.printf("Size: %u\n",
        static_cast<unsigned>(components.size()));
}

static void test_concurrent_remove_insert() {
    Serial.println("Concurrent removal and insertion");

    components.clear();

    char tag[25];

    for (std::size_t i = 0; i < components.capacity(); i++) {
        snprintf(tag, sizeof(tag), "Component%zu", i);

        if (!components.put(tag, LogLevel::INFO)) {
            Serial.println("Initial insertion failed");
            return;
        }
    }

    first_params.tag = "Component0";
    second_params.tag = "Component1";

    bool ok = run_component_tasks(remove_insert_task);

    ok = ok && components.size() == components.capacity();

    for (std::size_t i = 0; i < components.capacity(); i++) {
        snprintf(tag, sizeof(tag), "Component%zu", i);

        LogLevel level = LogLevel::NONE;

        LogLevel expected = (i < 2)
            ? LogLevel::DEBUG
            : LogLevel::INFO;

        if (!components.get(tag, level) ||
            level != expected) {
            ok = false;
            Serial.printf("Unexpected entry: %s\n", tag);
        }
    }

    Serial.printf("Result: %s\n", ok ? "PASS" : "FAIL");
    Serial.printf("Size: %u\n",
        static_cast<unsigned>(components.size()));
}

static void test_concurrent_same_tag() {
    Serial.println("Concurrent insertion of same tag");

    components.clear();

    first_params.tag = "Climate";
    second_params.tag = "Climate";

    bool ok = run_component_tasks(insert_task);

    LogLevel level = LogLevel::NONE;

    ok = ok
        && components.size() == 1
        && components.get("Climate", level)
        && level == LogLevel::VERBOSE;

    Serial.printf("Result: %s\n", ok ? "PASS" : "FAIL");
    Serial.printf("Size: %u\n",
        static_cast<unsigned>(components.size()));
}

static void test_component_macros() {
    setup_logging(LogLevel::WARNING);

    set_log_level("Climate", LogLevel::DEBUG);
    set_log_level("Heartbeat", LogLevel::NONE);

    log_info("Climate", "Climate info");
    log_debug("Climate", "Climate debug");
    log_verbose("Climate", "Climate verbose");

    log_warning("Storage", "Storage warning");
    log_info("Storage", "Storage info");

    log_error("Heartbeat", "Heartbeat error");

    reset_log_level("Climate");

    log_info("Climate", "Climate info after reset");
    log_warning("Climate", "Climate warning after reset");
}


static void log_output_task(void* pvParameters) {
    auto* params = static_cast<LogTaskParams*>(pvParameters);

    while (!start_test.load()) {
        vTaskDelay(1);
    }

    for (int i = 0; i < MESSAGE_COUNT; ++i) {
        log_info(
            params->tag,
            "Message %03d: ABCDEFGHIJKLMNOPQRSTUVWXYZ "
            "abcdefghijklmnopqrstuvwxyz 0123456789",
            i
        );

        if (i % 10 == 0) {
            vTaskDelay(1);
        }
    }

    params->done.store(true);
    vTaskDelete(nullptr);
}

static bool test_concurrent_log_output() {
    Serial.println("\n=== Concurrent log output ===");

    setup_logging(LogLevel::INFO);

    start_test.store(false);
    task_a.done.store(false);
    task_b.done.store(false);

    TaskHandle_t handle_a = nullptr;
    TaskHandle_t handle_b = nullptr;

    BaseType_t result_a = xTaskCreatePinnedToCore(
        log_output_task,
        "LogTaskA",
        4096,
        &task_a,
        1,
        &handle_a,
        0
    );

    BaseType_t result_b = xTaskCreatePinnedToCore(
        log_output_task,
        "LogTaskB",
        4096,
        &task_b,
        1,
        &handle_b,
        1
    );

    if (result_a != pdPASS || result_b != pdPASS) {
        if (result_a == pdPASS) {
            vTaskDelete(handle_a);
        }
        if (result_b == pdPASS) {
            vTaskDelete(handle_b);
        }

        Serial.printf("Result: %s\n", "FAIL");
        return false;
    }

    start_test.store(true);

    while (!task_a.done.load() || !task_b.done.load()) {
        vTaskDelay(1);
    }

    Serial.printf("Result: %s\n", "PASS");
    return true;
}

//--------------------------------
// Compile-time ceiling tests APP_LOG_LEVEL
//--------------------------------
// static int tag_counter = 0;
// static int argument_counter = 0;

// static int get_test_argument() {
//     return ++argument_counter;
// }

// static void reset_counters() {
//     tag_counter = 0;
//     argument_counter = 0;
// }

// static void emit_counted_messages() {
//     log_error(get_test_tag(), "Error: %d", get_test_argument());
//     log_warning(get_test_tag(), "Warning: %d", get_test_argument());
//     log_info(get_test_tag(), "Info: %d", get_test_argument());
//     log_debug(get_test_tag(), "Debug: %d", get_test_argument());
//     log_verbose(get_test_tag(), "Verbose: %d", get_test_argument());
//     log_trace(get_test_tag(), "Trace: %d", get_test_argument());
// }

// static bool check_counters(
//     int expected_tags,
//     int expected_arguments
// ) {
//     Serial.printf(
//         "Tags: %d (expected %d)\n",
//         tag_counter, expected_tags
//     );

//     Serial.printf(
//         "Arguments: %d (expected %d)\n",
//         argument_counter, expected_arguments
//     );

//     return tag_counter == expected_tags &&
//            argument_counter == expected_arguments;
// }

static bool test_compile_time_ceiling() {
    setup_logging(LogLevel::TRACE);
    reset_counters();

    emit_counted_messages();

    return check_counters(
        APP_LOG_LEVEL,
        APP_LOG_LEVEL
    );
}

static bool test_combined_filtering() {
    setup_logging(LogLevel::WARNING);
    reset_counters();

    emit_counted_messages();

    const int expected_arguments =
        APP_LOG_LEVEL < 2 ? APP_LOG_LEVEL : 2;

    return check_counters(
        APP_LOG_LEVEL,
        expected_arguments
    );
}

static bool test_override_above_ceiling() {
    setup_logging(LogLevel::NONE);

    if (!set_log_level("CompileTest", LogLevel::TRACE)) {
        return false;
    }

    reset_counters();
    emit_counted_messages();

    return check_counters(
        APP_LOG_LEVEL,
        APP_LOG_LEVEL
    );
}

static bool test_override_below_ceiling() {
    setup_logging(LogLevel::TRACE);

    if (!set_log_level("CompileTest", LogLevel::ERROR)) {
        return false;
    }

    reset_counters();
    emit_counted_messages();

    return check_counters(
        APP_LOG_LEVEL,
        APP_LOG_LEVEL > 0 ? 1 : 0
    );
}

static bool test_override_none() {
    setup_logging(LogLevel::TRACE);

    if (!set_log_level("CompileTest", LogLevel::NONE)) {
        return false;
    }

    reset_counters();
    emit_counted_messages();

    return check_counters(APP_LOG_LEVEL, 0);
}

static bool test_runtime_policy_independent() {
    setup_logging(LogLevel::TRACE);

    if (get_log_level() != LogLevel::TRACE) {
        return false;
    }

    if (!is_log_enabled(LogLevel::TRACE)) {
        return false;
    }

    if (!set_log_level("CompileTest", LogLevel::DEBUG)) {
        return false;
    }

    return
        get_log_level("CompileTest") == LogLevel::DEBUG &&
        is_log_enabled("CompileTest", LogLevel::DEBUG) &&
        !is_log_enabled("CompileTest", LogLevel::VERBOSE);
}


static void run_test(
    const char* name,
    bool (*test)()
) {
    Serial.printf("\n--- %s ---\n", name);

    const bool passed = test();

    Serial.printf("Result: %s\n", passed ? "PASS" : "FAIL");
}

static void test_compile_time_filtering() {
    Serial.printf(
        "\nAPP_LOG_LEVEL: %d\n"
        "CORE_DEBUG_LEVEL: %d\n",
        APP_LOG_LEVEL,
        CORE_DEBUG_LEVEL
    );

    run_test("Compile-time ceiling",
             test_compile_time_ceiling);

    run_test("Combined filtering",
             test_combined_filtering);

    run_test("Override above ceiling",
             test_override_above_ceiling);

    run_test("Override below ceiling",
             test_override_below_ceiling);

    run_test("Override NONE",
             test_override_none);

    run_test("Runtime policy independent",
             test_runtime_policy_independent);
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

    // thread safety
    test_concurrent_read_write();
    test_concurrent_remove_insert();
    test_concurrent_same_tag();

    // logging macros
    test_component_macros();

    // component-level filtering
    test_component_overrides();
    test_default_level_change();
    test_component_level_changes();
    test_component_resets();
    test_logger_reinitialisation();
    test_suppressed_arguments();
    test_single_tag_evaluation();

    // custom backend thread safety
    test_concurrent_log_output();

    // compile-time ceiling (app-level)
    test_compile_time_filtering();
}
 
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}


void loop() {
    heartbeat();
}