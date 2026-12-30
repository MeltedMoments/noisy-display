// test_construction.cpp

#include <unity.h>
#include <string>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"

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
// Construction and filesystem side effects
// --------------------------------------------------

static void test_constructor_does_not_create_file() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(file_exists(first_path.c_str()));
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_construction_tests() {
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
    
    // construction and filesystem side effects
    RUN_TEST(test_constructor_does_not_create_file);

}
