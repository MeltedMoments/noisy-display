// test_append.cpp

#include <unity.h>
#include <limits>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"

// static constexpr ClimateReading readings[] {
//     {1234567890, 21.5f, 65.0f},
//     {1234567905, 22.0f, 64.5f},
//     {1234567920, 22.5f, 63.0f},
//     {1234567935, 23.0f, 62.5f},
//     {1234567950, 23.5f, 61.0f}
// };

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

static void assert_append_rejected(
    const void* original_data,
    std::size_t original_size
) {
    write_test_bytes(
        first_path.c_str(),
        original_data,
        original_size
    );

    auto store = make_climate_store();

    TEST_ASSERT_FALSE(store.append(readings[0]));

    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));

    TEST_ASSERT_EQUAL_UINT(
        original_size, store.file_size()
    );

    FILE* file = std::fopen(first_path.c_str(), "rb");
    TEST_ASSERT_NOT_NULL(file);

    const auto* expected =
        static_cast<const unsigned char*>(original_data);

    for (std::size_t i = 0; i < original_size; ++i) {
        TEST_ASSERT_EQUAL_INT(
            expected[i], std::fgetc(file)
        );
    }

    TEST_ASSERT_EQUAL_INT(EOF, std::fgetc(file));
    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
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
// Invalid destination
// --------------------------------------------------

static void test_append_missing_file() {
    auto store = make_climate_store();

    TEST_ASSERT_FALSE(store.append(readings[0]));
    TEST_ASSERT_FALSE(file_exists(first_path.c_str()));
}

static void test_append_empty_file() {
    const char unused = 0;

    assert_append_rejected(&unused, 0);
}

static void test_append_invalid_magic() {
    auto header = make_test_header();
    header.magic = {'B', 'A', 'D', '!'};

    assert_append_rejected(&header, sizeof(header));
}

static void test_append_wrong_header_version() {
    auto header = make_test_header();
    ++header.header_version;

    assert_append_rejected(&header, sizeof(header));
}

static void test_append_wrong_record_version() {
    auto header = make_test_header();
    ++header.record_version;

    assert_append_rejected(&header, sizeof(header));
}

static void test_append_wrong_record_type() {
    auto header = make_test_header();
    ++header.record_type;

    assert_append_rejected(&header, sizeof(header));
}

static void test_append_wrong_record_size() {
    auto header = make_test_header();
    ++header.record_size;

    assert_append_rejected(&header, sizeof(header));
}

static void test_append_partial_tail() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    // Independently write an incomplete record.
    FILE* file = std::fopen(first_path.c_str(), "ab");
    TEST_ASSERT_NOT_NULL(file);

    constexpr std::size_t tail_size = 5;

    TEST_ASSERT_EQUAL_UINT(
        tail_size,
        std::fwrite(&readings[0], 1, tail_size, file)
    );

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    TEST_ASSERT_FALSE(store.append(readings[1]));

    TEST_ASSERT_EQUAL_UINT(
        sizeof(RecordFileHeader) + tail_size,
        store.file_size()
    );

    TEST_ASSERT_EQUAL_UINT(0, store.record_count());
    TEST_ASSERT_FALSE(store.is_aligned());
}

static void test_append_directory() {
    RecordStore<ClimateReading> store(
        test_directory.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    TEST_ASSERT_FALSE(store.append(readings[0]));
    TEST_ASSERT_TRUE(dir_exists(test_directory.c_str()));
}

static void test_append_zero_records_missing_file() {
    auto store = make_climate_store();

    TEST_ASSERT_FALSE(store.append(nullptr, 0));
    TEST_ASSERT_FALSE(file_exists(first_path.c_str()));
}

static void test_append_zero_records_invalid_header() {
    auto header = make_test_header();
    ++header.record_size;
    write_test_bytes(
        first_path.c_str(), &header, sizeof(header)
    );

    auto store = make_climate_store();

    TEST_ASSERT_FALSE(store.append(nullptr, 0));
    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
    TEST_ASSERT_EQUAL_UINT(sizeof(header), store.file_size());
}

static void test_append_zero_records_unaligned_file() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    // Independently write an incomplete record.
    FILE* file = std::fopen(first_path.c_str(), "ab");
    TEST_ASSERT_NOT_NULL(file);
    constexpr std::size_t tail_size = 5;

    TEST_ASSERT_EQUAL_UINT(
        tail_size,
        std::fwrite(&readings[0], 1, tail_size, file)
    );

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    TEST_ASSERT_FALSE(store.append(nullptr, 0));
    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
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

    // invalid destination
    RUN_TEST(test_append_missing_file);
    RUN_TEST(test_append_empty_file);
    RUN_TEST(test_append_invalid_magic);
    RUN_TEST(test_append_wrong_header_version);
    RUN_TEST(test_append_wrong_record_version);
    RUN_TEST(test_append_wrong_record_type);
    RUN_TEST(test_append_wrong_record_size);
    RUN_TEST(test_append_partial_tail);
    RUN_TEST(test_append_directory);
    RUN_TEST(test_append_zero_records_missing_file);
    RUN_TEST(test_append_zero_records_invalid_header);
    RUN_TEST(test_append_zero_records_unaligned_file);
}
