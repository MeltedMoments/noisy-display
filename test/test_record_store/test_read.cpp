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

static void test_read_all_records() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading results[5] {};

    TEST_ASSERT_EQUAL_UINT(5, store.read(0, results, 5));

    assert_readings_equal(readings, results, 5);
}

static void test_read_middle_records() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading results[2] {};

    TEST_ASSERT_EQUAL_UINT(2, store.read(2, results, 2));

    assert_readings_equal(readings + 2, results, 2);
}

static void test_read_last_record() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading result {};

    TEST_ASSERT_EQUAL_UINT(1, store.read(4, &result, 1));

    assert_readings_equal(readings + 4, &result, 1);
}

static void test_read_repeatedly() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading result {};

    for (std::size_t i = 0; i < 5; ++i) {
        TEST_ASSERT_EQUAL_UINT(
            1, store.read(i, &result, 1)
        );

        assert_readings_equal(readings + i, &result, 1);
    }
}

// --------------------------------------------------
// Boundary tests
// --------------------------------------------------
static void test_read_beyond_end() {
    create_read_test_file();

    auto store = make_climate_store();

    ClimateReading results[3] {
        sentinel, sentinel, sentinel
    };

    TEST_ASSERT_EQUAL_UINT(1, store.read(4, results, 3));

    assert_readings_equal(readings + 4, results, 1);
    assert_readings_equal(&sentinel, results + 1, 1);
    assert_readings_equal(&sentinel, results + 2, 1);
}


static void test_read_index_out_of_range() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_UINT(0, store.read(5, &result, 1));
    TEST_ASSERT_EQUAL_UINT(-1, store.read(6, &result, 1));

    TEST_ASSERT_EQUAL_UINT(
        -1,
        store.read(
            std::numeric_limits<std::size_t>::max(),
            &result,
            1
        )
    );

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_read_zero_records() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_UINT(0, store.read(0, &result, 0));
    TEST_ASSERT_EQUAL_UINT(0, store.read(0, nullptr, 0));

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_read_null_pointer() {
    create_read_test_file();

    auto store = make_climate_store();

    TEST_ASSERT_EQUAL_UINT(-1, store.read(0, nullptr, 1));
}

static void test_read_header_only() {
    auto store = make_climate_store();
    TEST_ASSERT_TRUE(store.create());

    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_UINT(0, store.read(0, &result, 1));

    assert_readings_equal(&sentinel, &result, 1);
}

// --------------------------------------------------
// invalid and damaged files
// --------------------------------------------------
static void test_read_missing_file() {
    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_UINT(-1, store.read(0, &result, 1));

    assert_readings_equal(&sentinel, &result, 1);
    TEST_ASSERT_FALSE(file_exists(first_path.c_str()));
}

static void test_read_invalid_header() {
    auto header = make_test_header();
    ++header.record_version;

    create_read_test_file();

    FILE* file = std::fopen(first_path.c_str(), "r+b");
    TEST_ASSERT_NOT_NULL(file);

    TEST_ASSERT_EQUAL_UINT(
        1, std::fwrite(&header, sizeof(header), 1, file)
    );

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_UINT(-1, store.read(0, &result, 1));

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_read_incomplete_header() {
    const auto header = make_test_header();

    write_test_bytes(
        first_path.c_str(), &header, sizeof(header) - 1
    );

    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_UINT(-1, store.read(0, &result, 1));

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_read_partial_tail() {
    create_read_test_file(3, 5);

    auto store = make_climate_store();

    ClimateReading results[4] {
        sentinel, sentinel, sentinel, sentinel
    };

    TEST_ASSERT_FALSE(store.is_aligned());

    TEST_ASSERT_EQUAL_UINT(3, store.read(0, results, 4));

    assert_readings_equal(readings, results, 3);
    assert_readings_equal(&sentinel, results + 3, 1);

    // Reading must not repair or modify the file.
    TEST_ASSERT_FALSE(store.is_aligned());

    TEST_ASSERT_EQUAL_UINT(
        sizeof(RecordFileHeader) +
            3 * sizeof(ClimateReading) + 5,
        store.file_size()
    );
}


// --------------------------------------------------
// Read first records
// --------------------------------------------------
static void test_first_records() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading results[3] {};

    TEST_ASSERT_EQUAL_INT(3, store.first(results, 3));

    assert_readings_equal(readings, results, 3);
}

static void test_first_all_records() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading results[5] {};

    TEST_ASSERT_EQUAL_INT(5, store.first(results, 5));

    assert_readings_equal(readings, results, 5);
}

static void test_first_more_than_available() {
    create_read_test_file(2);

    auto store = make_climate_store();
    ClimateReading results[3] {
        sentinel, sentinel, sentinel
    };

    TEST_ASSERT_EQUAL_INT(2, store.first(results, 3));

    assert_readings_equal(readings, results, 2);
    assert_readings_equal(&sentinel, results + 2, 1);
}

// --------------------------------------------------
// Last records
// --------------------------------------------------
static void test_last_single_record() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading result {};

    TEST_ASSERT_EQUAL_INT(1, store.last(&result, 1));

    assert_readings_equal(readings + 4, &result, 1);
}

static void test_last_records() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading results[3] {};

    TEST_ASSERT_EQUAL_INT(3, store.last(results, 3));

    assert_readings_equal(readings + 2, results, 3);
}

static void test_last_all_records() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading results[5] {};

    TEST_ASSERT_EQUAL_INT(5, store.last(results, 5));

    assert_readings_equal(readings, results, 5);
}

static void test_last_more_than_available() {
    create_read_test_file(2);

    auto store = make_climate_store();
    ClimateReading results[3] {
        sentinel, sentinel, sentinel
    };

    TEST_ASSERT_EQUAL_INT(2, store.last(results, 3));

    assert_readings_equal(readings, results, 2);
    assert_readings_equal(&sentinel, results + 2, 1);
}

// --------------------------------------------------
// First/Last boundary
// --------------------------------------------------
static void test_first_last_header_only() {
    auto store = make_climate_store();
    TEST_ASSERT_TRUE(store.create());

    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_INT(0, store.first(&result, 1));
    TEST_ASSERT_EQUAL_INT(0, store.last(&result, 1));

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_first_last_zero_count() {
    create_read_test_file();

    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_INT(0, store.first(&result, 0));
    TEST_ASSERT_EQUAL_INT(0, store.last(&result, 0));

    TEST_ASSERT_EQUAL_INT(0, store.first(nullptr, 0));
    TEST_ASSERT_EQUAL_INT(0, store.last(nullptr, 0));

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_first_last_null_pointer() {
    create_read_test_file();

    auto store = make_climate_store();

    TEST_ASSERT_EQUAL_INT(-1, store.first(nullptr, 1));
    TEST_ASSERT_EQUAL_INT(-1, store.last(nullptr, 1));
}

static void test_first_last_missing_file() {
    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_INT(-1, store.first(&result, 1));
    TEST_ASSERT_EQUAL_INT(-1, store.last(&result, 1));

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_first_last_invalid_header() {
    auto header = make_test_header();
    ++header.record_version;

    write_test_bytes(
        first_path.c_str(), &header, sizeof(header)
    );

    auto store = make_climate_store();
    ClimateReading result = sentinel;

    TEST_ASSERT_EQUAL_INT(-1, store.first(&result, 1));
    TEST_ASSERT_EQUAL_INT(-1, store.last(&result, 1));

    assert_readings_equal(&sentinel, &result, 1);
}

static void test_first_last_partial_tail() {
    create_read_test_file(5, 5);

    auto store = make_climate_store();
    ClimateReading results[2] {};

    TEST_ASSERT_EQUAL_INT(2, store.first(results, 2));
    assert_readings_equal(readings, results, 2);

    TEST_ASSERT_EQUAL_INT(2, store.last(results, 2));
    assert_readings_equal(readings + 3, results, 2);

    TEST_ASSERT_FALSE(store.is_aligned());
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_read_tests() {    
    // basic reads
    RUN_TEST(test_read_single_record);
    RUN_TEST(test_read_all_records);
    RUN_TEST(test_read_middle_records);
    RUN_TEST(test_read_last_record);
    RUN_TEST(test_read_repeatedly);

    // boundary
    RUN_TEST(test_read_beyond_end);
    RUN_TEST(test_read_index_out_of_range);
    RUN_TEST(test_read_zero_records);
    RUN_TEST(test_read_null_pointer);
    RUN_TEST(test_read_header_only);

    // invalid and damaged files
    RUN_TEST(test_read_missing_file);
    RUN_TEST(test_read_invalid_header);
    RUN_TEST(test_read_incomplete_header);
    RUN_TEST(test_read_partial_tail);

    // first records
    RUN_TEST(test_first_records);
    RUN_TEST(test_first_all_records);
    RUN_TEST(test_first_more_than_available);

    // last records
    RUN_TEST(test_last_single_record);
    RUN_TEST(test_last_records);
    RUN_TEST(test_last_all_records);
    RUN_TEST(test_last_more_than_available);

    // first/last boundaries
    RUN_TEST(test_first_last_header_only);
    RUN_TEST(test_first_last_zero_count);
    RUN_TEST(test_first_last_null_pointer);
    RUN_TEST(test_first_last_missing_file);
    RUN_TEST(test_first_last_invalid_header);
    RUN_TEST(test_first_last_partial_tail);
}
