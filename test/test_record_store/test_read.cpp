// test_read.cpp

#include <unity.h>
#include <limits>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"

// --------------------------------------------------
// Helpers
// --------------------------------------------------
static void create_read_test_file(
    std::size_t count = 5,
    std::size_t trailing_bytes = 0
) {
    const auto header = make_test_header();

    write_test_bytes(
        first_path.c_str(), &header, sizeof(header)
    );

    FILE* file = std::fopen(first_path.c_str(), "ab");
    TEST_ASSERT_NOT_NULL(file);

    TEST_ASSERT_EQUAL_UINT(
        count,
        std::fwrite(readings, sizeof(ClimateReading), count, file)
    );

    for (std::size_t i = 0; i < trailing_bytes; ++i) {
        TEST_ASSERT_EQUAL_INT(0, std::fputc(0, file));
    }

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
}

static void assert_readings_equal(
    const ClimateReading* expected,
    const ClimateReading* actual,
    std::size_t count
) {
    for (std::size_t i = 0; i < count; ++i) {
        TEST_ASSERT_EQUAL_UINT32(
            expected[i].timestamp, actual[i].timestamp
        );

        TEST_ASSERT_EQUAL_FLOAT(
            expected[i].temperature, actual[i].temperature
        );

        TEST_ASSERT_EQUAL_FLOAT(
            expected[i].humidity, actual[i].humidity
        );
    }
}
// --------------------------------------------------
// basic reading
// --------------------------------------------------


static void test_read_single_record() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading result {};

    TEST_ASSERT_EQUAL_UINT(1, store.read(0, &result, 1));

    assert_readings_equal(readings, &result, 1);
}


// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_read_tests() {    
    // successful append
    RUN_TEST(test_read_single_record);
    // RUN_TEST(test_append_single_records_repeatedly);
    // RUN_TEST(test_append_multiple_records);
    // RUN_TEST(test_append_multiple_batches);
    // RUN_TEST(test_append_mixed_single_and_multiple);
    // RUN_TEST(test_append_after_object_recreation);

    // // argument boundary
    // RUN_TEST(test_append_zero_records);
    // RUN_TEST(test_append_null_zero_records);
    // RUN_TEST(test_append_null_positive_count);

    // // overflow
    // RUN_TEST(test_append_count_overflow);

    // // invalid destination
    // RUN_TEST(test_append_missing_file);
    // RUN_TEST(test_append_empty_file);
    // RUN_TEST(test_append_invalid_magic);
    // RUN_TEST(test_append_wrong_header_version);
    // RUN_TEST(test_append_wrong_record_version);
    // RUN_TEST(test_append_wrong_record_type);
    // RUN_TEST(test_append_wrong_record_size);
    // RUN_TEST(test_append_partial_tail);
    // RUN_TEST(test_append_directory);
    // RUN_TEST(test_append_zero_records_missing_file);
    // RUN_TEST(test_append_zero_records_invalid_header);
    // RUN_TEST(test_append_zero_records_unaligned_file);
}
