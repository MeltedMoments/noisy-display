// concurrent_store_test.cpp

#include <Arduino.h>
#include <cstdint>

#include "LittleFS.h"
#include "storage/record_store.h"
#include "utilities/heartbeat.h"
#include "services/littlefs_service.h"
#include "logging/logger.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <atomic>
#include <algorithm>

static constexpr std::size_t NUM_WRITERS = 2;
static constexpr std::size_t RECORDS_PER_WRITER = 100;
static constexpr std::size_t TOTAL_RECORDS =
    NUM_WRITERS * RECORDS_PER_WRITER;

struct ClimateReading {
    uint32_t timestamp;
    float temperature;
    float humidity;
};
static_assert(
    sizeof(ClimateReading) == 12,
    "Unexpected ClimateReading size"
);

static std::atomic<unsigned int> writers_ready{0};
static std::atomic<unsigned int> writers_done{0};
static std::atomic<unsigned int> write_failures{0};
static std::atomic<bool> start_writing{false};

static constexpr char TAG[] = "RecordStoreTest";    // Logging
static constexpr char RECORD_PATH[] = "/littlefs/concurrent_test.bin";

static constexpr uint32_t RECORD_TYPE = 1;
static constexpr uint16_t RECORD_VERSION = 1;

static RecordStore<ClimateReading> concurrent_store {
    RECORD_PATH,
    RECORD_TYPE,
    RECORD_VERSION
};

struct WriterConfig {
    std::size_t id;
};

static WriterConfig writer_configs[NUM_WRITERS] {
    {0},
    {1}
};

static void writer_task(void* parameter) {
    const auto& config =
        *static_cast<const WriterConfig*>(parameter);

    Serial.printf("Writer %zu running on core %d\n",
                  config.id, xPortGetCoreID());

    ++writers_ready;

    while (!start_writing.load()) {
        vTaskDelay(1);
    }

    for (std::size_t i = 0; i < RECORDS_PER_WRITER; ++i) {
        const ClimateReading reading {
            static_cast<uint32_t>(
                config.id * RECORDS_PER_WRITER + i
            ),
            static_cast<float>(config.id),
            static_cast<float>(i)
        };

        if (!concurrent_store.append(reading)) {
            ++write_failures;
        }

        vTaskDelay(1);
    }

    Serial.printf("Writer %zu finished\n", config.id);

    ++writers_done;

    vTaskDelete(nullptr);
}

static void verify_concurrent_store() {
    Serial.printf("Write failures: %u\n",
                  write_failures.load());

    Serial.printf("Record count:   %zu\n",
                  concurrent_store.record_count());

    Serial.printf("File size:      %zu\n",
                  concurrent_store.file_size());

    bool success =
        write_failures.load() == 0
        && concurrent_store.is_header_valid()
        && concurrent_store.is_aligned()
        && concurrent_store.record_count() == TOTAL_RECORDS;

    static ClimateReading records[TOTAL_RECORDS];

    const auto count = concurrent_store.read(
        0, records, TOTAL_RECORDS
    );

    if (count != TOTAL_RECORDS) {
        Serial.println("Failed to retrieve all records");
        return;
    }

    std::sort(
        records,
        records + TOTAL_RECORDS,
        [](const ClimateReading& a,
           const ClimateReading& b) {
            return a.timestamp < b.timestamp;
        }
    );

    for (std::size_t i = 0; i < TOTAL_RECORDS; ++i) {
        if (records[i].timestamp != i
            || records[i].temperature !=
                static_cast<float>(i / RECORDS_PER_WRITER)
            || records[i].humidity !=
                static_cast<float>(i % RECORDS_PER_WRITER)) {

            Serial.printf("Invalid record at index %zu\n", i);
            success = false;
        }
    }

    Serial.printf("Concurrent write test: %s\n",
                  success ? "PASS" : "FAIL");
}

void test_concurrent_record_store() {
    if (concurrent_store.exists()) {
        if (!concurrent_store.remove()) {
            Serial.println("Failed to remove test file");
            return;
        }
    }

    if (!concurrent_store.create()) {
        Serial.println("Failed to create test file");
        return;
    }

    writers_ready.store(0);
    writers_done.store(0);
    write_failures.store(0);
    start_writing.store(false);

    TaskHandle_t handles[NUM_WRITERS] {};

    for (std::size_t i = 0; i < NUM_WRITERS; ++i) {
        const BaseType_t result = xTaskCreatePinnedToCore(
            writer_task,
            i == 0 ? "WriterA" : "WriterB",
            4096,
            &writer_configs[i],
            1,
            &handles[i],
            static_cast<BaseType_t>(i)
        );

        if (result != pdPASS) {
            Serial.println("Failed to create writer task");

            for (std::size_t j = 0; j < i; ++j) {
                vTaskDelete(handles[j]);
            }

            return;
        }
    }

    while (writers_ready.load() < NUM_WRITERS) {
        vTaskDelay(1);
    }

    Serial.println("Both writers ready");
    start_writing.store(true);

    while (writers_done.load() < NUM_WRITERS) {
        vTaskDelay(1);
    }

    Serial.println("Both writers finished");

    verify_concurrent_store();
}

void setup() {
    Serial.begin(115200);
    delay(5000);
    setup_logging(LogLevel::DEBUG);
    set_log_level("Heartbeat", LogLevel::INFO);
    setup_heartbeat();
    
    log_info(TAG, "Hello, mounting file system");
    if (!LittleFS.begin(false)){
      log_error(TAG, "An Error has occurred while mounting LittleFS");
      return;
    }

    uint32_t start = millis();
    test_concurrent_record_store();
    uint32_t end = millis();
    log_info(TAG, "That took %zu millisecs", end - start);
    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}