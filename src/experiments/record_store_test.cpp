// record_store_test.cpp

#include <Arduino.h>
#include <cstdint>

#include "LittleFS.h"
#include "storage/record_store.h"
#include "utilities/heartbeat.h"
#include "services/littlefs_service.h"
#include "logging/logger.h"

static constexpr char TAG[] = "RecordStoreTest";    // Logging
static constexpr char RECORD_PATH[] = "/littlefs/climate_test.bin";

static constexpr uint32_t RECORD_TYPE = 1;
static constexpr uint16_t RECORD_VERSION = 1;

struct ClimateReading {
    uint32_t timestamp;
    float temperature;
    float humidity;
};
static_assert(
    sizeof(ClimateReading) == 12,
    "Unexpected ClimateReading size"
);

static RecordStore<ClimateReading> store {
    RECORD_PATH,
    RECORD_TYPE,
    RECORD_VERSION
};

static bool simulate_partial_record() {
    const uint8_t partial[] {
        0xAB, 0xCD, 0xEF, 0x12, 0x34
    };

    FileDescriptor fd {
        ::open(store.path(), O_WRONLY | O_APPEND)
    };

    if (!fd.is_valid()) {
        return false;
    }

    const auto written =
        ::write(fd.get(), partial, sizeof(partial));

    const bool closed = fd.close();

    return written == sizeof(partial) && closed;
}

static const char* yes_no(bool value) {
    return value ? "yes" : "no";
}

static void display_store_info() {
    Serial.printf("Path:            %s\n", store.path());
    Serial.printf("Exists:          %s\n", yes_no(store.exists()));
    Serial.printf("Header valid:    %s\n", yes_no(store.is_header_valid()));
    Serial.printf("Aligned:         %s\n", yes_no(store.is_aligned()));
    Serial.printf("Header size:     %zu\n", store.header_size());
    Serial.printf("Record size:     %zu\n", store.record_size());
    Serial.printf("File size:       %zu\n", store.file_size());
    Serial.printf("Record count:    %zu\n", store.record_count());
}

static void display_recent_records() {
    ClimateReading readings[5];

    const auto count = store.last(readings, 5);

    if (count < 0) {
        Serial.println("Failed to retrieve records");
        return;
    }

    Serial.printf("Retrieved %d records:\n",
                  static_cast<int>(count));

    for (ssize_t i = 0; i < count; ++i) {
        const auto& reading = readings[i];

        Serial.printf("  %lu: %.2f C, %.2f %%\n",
                      static_cast<unsigned long>(reading.timestamp),
                      reading.temperature,
                      reading.humidity);
    }
}

void append_record() {
    const auto index = store.record_count();
    const ClimateReading reading {
        static_cast<uint32_t>(123456 + index * 15),
        21.5f + static_cast<float>(index) / 10,
        65.2f + static_cast<float>(index) / 10
    };

    if (!store.append(reading)) {
        Serial.println("Failed to append record");
    }

    Serial.println("---- AFTER append");
    display_store_info();
    display_recent_records();

}

void test_record_store() {
    if (!store.exists()) {
        if (!store.create()) {
            Serial.println("Failed to create record store");
            return;
        }
    }

    Serial.println("---- BEFORE append");
    display_store_info();

    append_record();
}

static void test_record_recovery() {
    const auto original_size = store.file_size();
    const auto original_count = store.record_count();

    if (!simulate_partial_record()) {
        Serial.println("Failed to simulate partial record");
        return;
    }

    Serial.println("\nBefore recovery");
    display_store_info();

    if (!store.recover()) {
        Serial.println("Recovery failed");
        return;
    }

    Serial.println("\nAfter recovery");
    display_store_info();

     const bool success =
        store.file_size() == original_size
        && store.record_count() == original_count
        && store.is_aligned()
        && store.is_header_valid();

    Serial.printf("Recovery test: %s\n",
                  success ? "PASS" : "FAIL");

    display_recent_records();

    append_record();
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

    test_record_store();
    test_record_recovery();

    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}