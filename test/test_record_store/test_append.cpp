// test_append.cpp

#include <unity.h>
#include <limits>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"

static constexpr ClimateReading readings[] {
    {1234567890, 21.5f, 65.0f},
    {1234567905, 22.0f, 64.5f},
    {1234567920, 22.5f, 63.0f},
    {1234567935, 23.0f, 62.5f},
    {1234567950, 23.5f, 61.0f}
};

static void assert_file_contents(
    const ClimateReading* expected,
    std::size_t count
) {
    FILE* file = std::fopen(first_path.c_str(), "rb");
    TEST_ASSERT_NOT_NULL(file);

    RecordFileHeader header {};

    TEST_ASSERT_EQUAL_UINT(
        1, std::fread(&header, sizeof(header), 1, file)
    );

    assert_headers_equal(make_test_header(), header);

    for (std::size_t i = 0; i < count; ++i) {
        ClimateReading actual {};

        TEST_ASSERT_EQUAL_UINT(
            1, std::fread(&actual, sizeof(actual), 1, file)
        );

        TEST_ASSERT_EQUAL_UINT32(
            expected[i].timestamp, actual.timestamp
        );

        TEST_ASSERT_EQUAL_FLOAT(
            expected[i].temperature, actual.temperature
        );

        TEST_ASSERT_EQUAL_FLOAT(
            expected[i].humidity, actual.humidity
        );
    }

    // No unexpected trailing data.
    TEST_ASSERT_EQUAL_INT(EOF, std::fgetc(file));
    TEST_ASSERT_TRUE(std::feof(file));

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    auto store = make_climate_store();

    TEST_ASSERT_EQUAL_UINT(
        sizeof(RecordFileHeader) +
            count * sizeof(ClimateReading),
        store.file_size()
    );

    TEST_ASSERT_EQUAL_UINT(count, store.record_count());
    TEST_ASSERT_TRUE(store.is_aligned());
}

// --------------------------------------------------
// successful append 
// --------------------------------------------------
static void test_append_single_record() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_TRUE(store.append(readings[0]));

    assert_file_contents(readings, 1);
}

static void test_append_single_records_repeatedly() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    for (std::size_t i = 0; i < 5; ++i) {
        TEST_ASSERT_TRUE(store.append(readings[i]));

        assert_file_contents(readings, i + 1);
    }
}

static void test_append_multiple_records() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_TRUE(store.append(readings, 5));

    assert_file_contents(readings, 5);
}

static void test_append_multiple_batches() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    TEST_ASSERT_TRUE(store.append(readings, 2));
    assert_file_contents(readings, 2);

    TEST_ASSERT_TRUE(store.append(readings + 2, 3));
    assert_file_contents(readings, 5);
}

static void test_append_mixed_single_and_multiple() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    TEST_ASSERT_TRUE(store.append(readings[0]));
    TEST_ASSERT_TRUE(store.append(readings + 1, 3));
    TEST_ASSERT_TRUE(store.append(readings[4]));

    assert_file_contents(readings, 5);
}

static void test_append_after_object_recreation() {
    {
        auto store = make_climate_store();

        TEST_ASSERT_TRUE(store.create());
        TEST_ASSERT_TRUE(store.append(readings, 2));
    }

    {
        auto store = make_climate_store();

        TEST_ASSERT_TRUE(store.append(readings + 2, 3));
    }

    assert_file_contents(readings, 5);
}

// --------------------------------------------------
// Argument boundary
// --------------------------------------------------

static void test_append_zero_records() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_TRUE(store.append(readings, 2));

    TEST_ASSERT_TRUE(store.append(readings, 0));

    assert_file_contents(readings, 2);
}

static void test_append_null_zero_records() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    TEST_ASSERT_TRUE(store.append(nullptr, 0));

    assert_file_contents(nullptr, 0);
}

static void test_append_null_positive_count() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());
    TEST_ASSERT_TRUE(store.append(readings[0]));

    TEST_ASSERT_FALSE(store.append(nullptr, 1));

    assert_file_contents(readings, 1);
}

// --------------------------------------------------
// Overflow
// --------------------------------------------------
static void test_append_count_overflow() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    const std::size_t count =
        std::numeric_limits<std::size_t>::max()
        / sizeof(ClimateReading) + 1;

    TEST_ASSERT_FALSE(store.append(readings, count));

    assert_file_contents(nullptr, 0);
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_append_tests() {    
    // successful append
    RUN_TEST(test_append_single_record);
    RUN_TEST(test_append_single_records_repeatedly);
    RUN_TEST(test_append_multiple_records);
    RUN_TEST(test_append_multiple_batches);
    RUN_TEST(test_append_mixed_single_and_multiple);
    RUN_TEST(test_append_after_object_recreation);

    // argument boundary
    RUN_TEST(test_append_zero_records);
    RUN_TEST(test_append_null_zero_records);
    RUN_TEST(test_append_null_positive_count);

    // overflow
    RUN_TEST(test_append_count_overflow);
}
