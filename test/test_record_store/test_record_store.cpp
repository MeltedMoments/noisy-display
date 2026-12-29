
#include <unity.h>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>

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

static std::string test_directory;
static std::string first_path;
static std::string second_path;

// Independent filesystem helpers
static bool file_exists(const char* path) {
    struct stat info {};
    return ::stat(path, &info) == 0
        && S_ISREG(info.st_mode);
}

static void create_test_file(const char* path) {
    FILE* file = std::fopen(path, "wb");

    TEST_ASSERT_NOT_NULL(file);
    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
}


// Fixtures

void setUp() {
    char directory[] = "/tmp/record_store_test_XXXXXX";

    char* result = ::mkdtemp(directory);
    TEST_ASSERT_NOT_NULL(result);

    test_directory = result;
    first_path = test_directory + "/climate.bin";
    second_path = test_directory + "/second.bin";
}


void tearDown() {
    if (!test_directory.empty()) {
        std::remove(first_path.c_str());
        std::remove(second_path.c_str());

        ::rmdir(test_directory.c_str());
    }

    test_directory.clear();
    first_path.clear();
    second_path.clear();
}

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
// Existence
// --------------------------------------------------

static void test_exists_missing_file() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.exists());
}

static void test_exists_directory_not_file() {
    RecordStore<ClimateReading> store(
        test_directory.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.exists());
}

static void test_exists_existing_file() {
    create_test_file(first_path.c_str());

    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.exists());
}

static void test_exists_reflects_external_changes() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.exists());

    create_test_file(first_path.c_str());

    TEST_ASSERT_TRUE(store.exists());

    TEST_ASSERT_EQUAL_INT(
        0,
        std::remove(first_path.c_str())
    );

    TEST_ASSERT_FALSE(store.exists());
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
    
    // construction and filesystem side effects
    RUN_TEST(test_constructor_does_not_create_file);

    // existence
    RUN_TEST(test_exists_missing_file);
    RUN_TEST(test_exists_directory_not_file);
    RUN_TEST(test_exists_existing_file);
    RUN_TEST(test_exists_reflects_external_changes);

    return UNITY_END();
}
