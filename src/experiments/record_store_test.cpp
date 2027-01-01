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

void test_record_store() {
    if (!store.exists()) {
        if (!store.create()) {
            Serial.println("Failed to create record store");
            return;
        }
    }

    display_store_info();

    const ClimateReading reading {
        123456,
        21.5f,
        65.2f
    };

    if (!store.append(reading)) {
        Serial.println("Failed to append record");
    }

    display_store_info();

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

    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}