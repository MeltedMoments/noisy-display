
#include <unity.h>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>

#include "storage/record_store.h"

struct ClimateReading {
    uint32_t timestamp;
    float temperature;
    float humidity;
};

struct NoiseReading {
    uint32_t timestamp;
    float decibels;
};

static constexpr uint32_t CLIMATE_RECORD_TYPE = 1;
static constexpr uint32_t NOISE_RECORD_TYPE = 2;

static constexpr uint16_t CLIMATE_RECORD_VERSION = 1;
static constexpr uint16_t NOISE_RECORD_VERSION = 2;


void setUp() {}

void tearDown() {}

// --------------------------------
// Test helpers
// --------------------------------

// --------------------------------------------------
// Configuration
// --------------------------------------------------

static void test_path() {
    RecordStore<ClimateReading> store(
        "/climate.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_STRING(
        "/climate.bin",
        store.path()
    );
}

static void test_record_type() {
    RecordStore<ClimateReading> store(
        "/climate.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_UINT32(
        CLIMATE_RECORD_TYPE,
        store.record_type()
    );
}

static void test_record_version() {
    RecordStore<ClimateReading> store(
        "/climate.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_UINT16(
        CLIMATE_RECORD_VERSION,
        store.record_version()
    );
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_path);
    RUN_TEST(test_record_type);
    RUN_TEST(test_record_version);

    return UNITY_END();
}
