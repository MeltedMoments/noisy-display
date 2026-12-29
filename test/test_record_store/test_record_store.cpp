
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

static void test_climate_record_size() {
    RecordStore<ClimateReading> store(
        "/climate.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_UINT(
        sizeof(ClimateReading),
        store.record_size()
    );
}

static void test_noise_record_size() {
    RecordStore<NoiseReading> store(
        "/noise.bin",
        NOISE_RECORD_TYPE,
        NOISE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_UINT(
        sizeof(NoiseReading),
        store.record_size()
    );
}

static void test_nested_path() {
    RecordStore<ClimateReading> store(
        "/measurements/climate/history.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_STRING(
        "/measurements/climate/history.bin",
        store.path()
    );
}

// --------------------------------------------------
// Path ownership
// --------------------------------------------------

static void test_path_is_owned() {
    char path[] = "/climate.bin";

    RecordStore<ClimateReading> store(
        path,
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    path[1] = 'X';

    TEST_ASSERT_EQUAL_STRING(
        "/climate.bin",
        store.path()
    );
}

static void test_path_from_temporary_string() {
    RecordStore<ClimateReading> store(
        std::string("/climate.bin").c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_STRING(
        "/climate.bin",
        store.path()
    );
}

// --------------------------------------------------
// Instance independence
// --------------------------------------------------
static void test_independent_paths() {
    RecordStore<ClimateReading> first(
        "/climate1.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    RecordStore<ClimateReading> second(
        "/climate2.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_STRING(
        "/climate1.bin",
        first.path()
    );

    TEST_ASSERT_EQUAL_STRING(
        "/climate2.bin",
        second.path()
    );
}

static void test_independent_configuration() {
    RecordStore<ClimateReading> climate(
        "/climate.bin",
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    RecordStore<NoiseReading> noise(
        "/noise.bin",
        NOISE_RECORD_TYPE,
        NOISE_RECORD_VERSION
    );

    TEST_ASSERT_EQUAL_UINT32(
        CLIMATE_RECORD_TYPE,
        climate.record_type()
    );

    TEST_ASSERT_EQUAL_UINT32(
        NOISE_RECORD_TYPE,
        noise.record_type()
    );

    TEST_ASSERT_EQUAL_UINT16(
        CLIMATE_RECORD_VERSION,
        climate.record_version()
    );

    TEST_ASSERT_EQUAL_UINT16(
        NOISE_RECORD_VERSION,
        noise.record_version()
    );

    TEST_ASSERT_EQUAL_UINT(
        sizeof(ClimateReading),
        climate.record_size()
    );

    TEST_ASSERT_EQUAL_UINT(
        sizeof(NoiseReading),
        noise.record_size()
    );
}


// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    // configuration
    RUN_TEST(test_path);
    RUN_TEST(test_record_type);
    RUN_TEST(test_record_version);
    RUN_TEST(test_climate_record_size);
    RUN_TEST(test_noise_record_size);
    RUN_TEST(test_nested_path);

    // path ownership
    RUN_TEST(test_path_is_owned);
    RUN_TEST(test_path_from_temporary_string);

    // instance independence
    RUN_TEST(test_independent_paths);
    RUN_TEST(test_independent_configuration);

    return UNITY_END();
}
