// test_file_lifecycle.cpp

#include <unity.h>
// #include <cstdint>
// #include <cstddef>
// #include <cstring>
// #include <string>
// #include <cstdio>
// #include <cstdlib>
// #include <sys/stat.h>
// #include <unistd.h>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"
// #include "logging/logger.h"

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
// Creation
// --------------------------------------------------

static void test_create_missing_file() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
    TEST_ASSERT_TRUE(store.exists());
}

static void test_create_existing_file_fails() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_FALSE(store.create());
    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
}

static void test_create_directory_not_file() {
    RecordStore<ClimateReading> store(
        test_directory.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.create());
    TEST_ASSERT_TRUE(dir_exists(test_directory.c_str()));
}

static void test_create_preserves_existing_contents() {
    const char original[] = "Existing file contents";

    FILE* file = std::fopen(first_path.c_str(), "wb");
    TEST_ASSERT_NOT_NULL(file);

    std::size_t written = std::fwrite(
        original, 1, sizeof(original), file
    );

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
    TEST_ASSERT_EQUAL_UINT(sizeof(original), written);

    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.create());

    char actual[sizeof(original)] {};

    file = std::fopen(first_path.c_str(), "rb");
    TEST_ASSERT_NOT_NULL(file);

    std::size_t bytes_read = std::fread(
        actual, 1, sizeof(actual), file
    );

    int next_byte = std::fgetc(file);

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    TEST_ASSERT_EQUAL_UINT(sizeof(original), bytes_read);

    TEST_ASSERT_EQUAL_MEMORY(
        original, actual, sizeof(original)
    );

    TEST_ASSERT_EQUAL_INT(EOF, next_byte);
}


static void test_create_missing_parent_directory() {
    std::string invalid_path =
        test_directory + "/missing/climate.bin";

    RecordStore<ClimateReading> store(
        invalid_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.create());
    TEST_ASSERT_FALSE(store.exists());
}


// --------------------------------------------------
// Removal
// --------------------------------------------------

static void test_remove_existing_file() {
    create_test_file(first_path.c_str());

    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.remove());
    TEST_ASSERT_FALSE(file_exists(first_path.c_str()));
    TEST_ASSERT_FALSE(store.exists());
}

static void test_remove_missing_file() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.remove());
}

static void test_remove_twice() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_TRUE(store.remove());
    TEST_ASSERT_FALSE(store.remove());
}

static void test_remove_directory_not_file() {
    RecordStore<ClimateReading> store(
        test_directory.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.remove());
    TEST_ASSERT_TRUE(dir_exists(test_directory.c_str()));
}

// --------------------------------------------------
// Lifecycle and instance independence
// --------------------------------------------------

static void test_recreate_after_removal() {
    RecordStore<ClimateReading> store(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_TRUE(store.remove());
    TEST_ASSERT_TRUE(store.create());

    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
}

static void test_file_operations_are_independent() {
    RecordStore<ClimateReading> first(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    RecordStore<ClimateReading> second(
        second_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(first.create());

    TEST_ASSERT_TRUE(first.exists());
    TEST_ASSERT_FALSE(second.exists());

    TEST_ASSERT_TRUE(second.create());
    TEST_ASSERT_TRUE(first.remove());

    TEST_ASSERT_FALSE(first.exists());
    TEST_ASSERT_TRUE(second.exists());
}

static void test_file_survives_object_destruction() {
    {
        RecordStore<ClimateReading> store(
            first_path.c_str(),
            CLIMATE_RECORD_TYPE,
            CLIMATE_RECORD_VERSION
        );

        TEST_ASSERT_TRUE(store.create());
    }

    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));

    RecordStore<ClimateReading> reopened(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(reopened.exists());
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_file_lifecycle_tests() {
    // existence
    RUN_TEST(test_exists_missing_file);
    RUN_TEST(test_exists_directory_not_file);
    RUN_TEST(test_exists_existing_file);
    RUN_TEST(test_exists_reflects_external_changes);
    
    // creation
    RUN_TEST(test_create_missing_file);
    RUN_TEST(test_create_existing_file_fails);
    RUN_TEST(test_create_directory_not_file);
    RUN_TEST(test_create_preserves_existing_contents);
    RUN_TEST(test_create_missing_parent_directory);

    // removal
    RUN_TEST(test_remove_existing_file);
    RUN_TEST(test_remove_missing_file);
    RUN_TEST(test_remove_twice);
    RUN_TEST(test_remove_directory_not_file);

    // lifecycle and instance independence
    RUN_TEST(test_recreate_after_removal);
    RUN_TEST(test_file_operations_are_independent);
    RUN_TEST(test_file_survives_object_destruction);
}
