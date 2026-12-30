
#include <unity.h>
// #include <cstdint>
// #include <cstddef>
// #include <cstring>
// #include <string>
// #include <cstdio>
// #include <cstdlib>
// #include <sys/stat.h>
#include <unistd.h>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"

// --------------------------------------------------
// Write header
// --------------------------------------------------
static void test_header_size() {
    TEST_ASSERT_EQUAL_UINT(16, sizeof(RecordFileHeader));
}

static void test_create_writes_header_only() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    struct stat info {};

    TEST_ASSERT_EQUAL_INT(
        0, ::stat(first_path.c_str(), &info)
    );

    TEST_ASSERT_EQUAL_UINT(
        sizeof(RecordFileHeader), info.st_size
    );
}

static void test_header_magic() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    const auto header = read_test_header(store.path());

    const char expected[] = {'R', 'S', 'T', 'R'};

    TEST_ASSERT_EQUAL_MEMORY(
        expected,
        header.magic.data(),
        sizeof(expected)
    );
}

static void test_header_version() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    const auto header = read_test_header(store.path());

    TEST_ASSERT_EQUAL_UINT16(1, header.header_version);
}

static void test_header_record_type() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    const auto header = read_test_header(store.path());

    TEST_ASSERT_EQUAL_UINT32(
        CLIMATE_RECORD_TYPE,
        header.record_type
    );
}

static void test_header_record_version() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    const auto header = read_test_header(store.path());

    TEST_ASSERT_EQUAL_UINT16(
        CLIMATE_RECORD_VERSION,
        header.record_version
    );
}

static void test_header_record_size() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    const auto header = read_test_header(store.path());

    TEST_ASSERT_EQUAL_UINT32(
        sizeof(ClimateReading),
        header.record_size
    );
}

static void test_header_different_record_type() {
    RecordStore<NoiseReading> store(
        first_path.c_str(),
        NOISE_RECORD_TYPE,
        NOISE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.create());

    const auto header = read_test_header(store.path());

    TEST_ASSERT_EQUAL_UINT32(
        NOISE_RECORD_TYPE, header.record_type
    );

    TEST_ASSERT_EQUAL_UINT16(
        NOISE_RECORD_VERSION, header.record_version
    );

    TEST_ASSERT_EQUAL_UINT32(
        sizeof(NoiseReading), header.record_size
    );
}

static void test_header_independent_configuration() {
    RecordStore<ClimateReading> first(
        first_path.c_str(), 100, 2
    );

    RecordStore<ClimateReading> second(
        second_path.c_str(), 200, 3
    );

    TEST_ASSERT_TRUE(first.create());
    TEST_ASSERT_TRUE(second.create());

    const auto first_header = read_test_header(first.path());
    const auto second_header = read_test_header(second.path());

    TEST_ASSERT_EQUAL_UINT32(100, first_header.record_type);
    TEST_ASSERT_EQUAL_UINT16(2, first_header.record_version);

    TEST_ASSERT_EQUAL_UINT32(200, second_header.record_type);
    TEST_ASSERT_EQUAL_UINT16(3, second_header.record_version);
}

static void test_recreate_writes_new_header() {
    {
        RecordStore<ClimateReading> store(
            first_path.c_str(), 100, 1
        );

        TEST_ASSERT_TRUE(store.create());
        TEST_ASSERT_TRUE(store.remove());
    }

    RecordStore<ClimateReading> store(
        first_path.c_str(), 200, 2
    );

    TEST_ASSERT_TRUE(store.create());

    const auto header = read_test_header(store.path());

    TEST_ASSERT_EQUAL_UINT32(200, header.record_type);
    TEST_ASSERT_EQUAL_UINT16(2, header.record_version);
}

// --------------------------------------------------
// Successful read header
// --------------------------------------------------
static void test_read_created_header() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    RecordFileHeader actual {};

    TEST_ASSERT_TRUE(store.read_header(actual));

    assert_headers_equal(make_test_header(), actual);
}

static void test_read_independently_written_header() {
    const auto expected = make_test_header();

    write_test_bytes(
        first_path.c_str(), &expected, sizeof(expected)
    );

    auto store = make_climate_store();

    RecordFileHeader actual {};

    TEST_ASSERT_TRUE(store.read_header(actual));
    assert_headers_equal(expected, actual);
}

static void test_read_header_with_records() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    // Independently append a record.
    const ClimateReading reading {
        1234567890, 21.5f, 65.0f
    };

    FILE* file = std::fopen(first_path.c_str(), "ab");
    TEST_ASSERT_NOT_NULL(file);

    const std::size_t written =
        std::fwrite(&reading, 1, sizeof(reading), file);

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
    TEST_ASSERT_EQUAL_UINT(sizeof(reading), written);

    RecordFileHeader actual {};

    TEST_ASSERT_TRUE(store.read_header(actual));
    assert_headers_equal(make_test_header(), actual);
}

static void test_read_header_repeatedly() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    for (int i = 0; i < 10; ++i) {
        RecordFileHeader actual {};

        TEST_ASSERT_TRUE(store.read_header(actual));
        assert_headers_equal(make_test_header(), actual);
    }
}

// --------------------------------------------------
// Unsuccessful read header
// --------------------------------------------------

static void test_read_header_missing_file() {
    auto store = make_climate_store();

    RecordFileHeader actual {};

    TEST_ASSERT_FALSE(store.read_header(actual));
}

static void test_read_header_empty_file() {
    create_test_file(first_path.c_str());

    auto store = make_climate_store();

    RecordFileHeader actual {};

    TEST_ASSERT_FALSE(store.read_header(actual));
}

static void test_read_header_incomplete() {
    const auto expected = make_test_header();

    auto store = make_climate_store();

    // Test every possible incomplete header length.
    for (std::size_t size = 1;
         size < sizeof(RecordFileHeader);
         ++size) {

        write_test_bytes(
            first_path.c_str(), &expected, size
        );

        RecordFileHeader actual {};

        TEST_ASSERT_FALSE(store.read_header(actual));
    }
}

static void test_read_header_directory() {
    RecordStore<ClimateReading> store(
        test_directory.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    RecordFileHeader actual {};

    TEST_ASSERT_FALSE(store.read_header(actual));
}

static void test_failed_read_preserves_output() {
    const auto original = make_test_header();

    RecordFileHeader incomplete = original;
    incomplete.magic = {'X', 'X', 'X', 'X'};

    write_test_bytes(
        first_path.c_str(),
        &incomplete,
        sizeof(incomplete) - 1
    );

    auto store = make_climate_store();

    RecordFileHeader actual = original;

    TEST_ASSERT_FALSE(store.read_header(actual));

    assert_headers_equal(original, actual);
}

static void test_failed_header_read_preserves_file() {
    const auto expected = make_test_header();
    const std::size_t size = sizeof(expected) - 1;

    write_test_bytes(first_path.c_str(), &expected, size);

    auto store = make_climate_store();
    RecordFileHeader actual {};

    TEST_ASSERT_FALSE(store.read_header(actual));
    TEST_ASSERT_TRUE(file_exists(first_path.c_str()));

    struct stat info {};
    TEST_ASSERT_EQUAL_INT(0, ::stat(first_path.c_str(), &info));
    TEST_ASSERT_EQUAL_UINT(size, info.st_size);
}
// --------------------------------------------------
// read header without validation
// --------------------------------------------------
static void test_read_header_invalid_magic() {
    auto expected = make_test_header();

    expected.magic = {'B', 'A', 'D', '!'};

    write_test_bytes(
        first_path.c_str(), &expected, sizeof(expected)
    );

    auto store = make_climate_store();

    RecordFileHeader actual {};

    TEST_ASSERT_TRUE(store.read_header(actual));
    assert_headers_equal(expected, actual);
}

static void test_read_header_incompatible_configuration() {
    auto expected = make_test_header();

    expected.header_version = 99;
    expected.record_version = 98;
    expected.record_type = 97;
    expected.record_size = 96;

    write_test_bytes(
        first_path.c_str(), &expected, sizeof(expected)
    );

    auto store = make_climate_store();

    RecordFileHeader actual {};

    TEST_ASSERT_TRUE(store.read_header(actual));
    assert_headers_equal(expected, actual);
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_header_tests() {    
    // write header
    RUN_TEST(test_header_size);
    RUN_TEST(test_create_writes_header_only);
    RUN_TEST(test_header_magic);
    RUN_TEST(test_header_version);
    RUN_TEST(test_header_record_type);
    RUN_TEST(test_header_record_version);
    RUN_TEST(test_header_record_size);
    RUN_TEST(test_header_different_record_type);
    RUN_TEST(test_header_independent_configuration);
    RUN_TEST(test_recreate_writes_new_header);

    // Successful read header
    RUN_TEST(test_read_created_header);
    RUN_TEST(test_read_independently_written_header);
    RUN_TEST(test_read_header_with_records);
    RUN_TEST(test_read_header_repeatedly);

    // Unsuccessful read header
    RUN_TEST(test_read_header_missing_file);
    RUN_TEST(test_read_header_empty_file);
    RUN_TEST(test_read_header_incomplete);
    RUN_TEST(test_read_header_directory);
    RUN_TEST(test_failed_read_preserves_output);
    RUN_TEST(test_failed_header_read_preserves_file);

    // read header without validation
    RUN_TEST(test_read_header_invalid_magic);
    RUN_TEST(test_read_header_incompatible_configuration);
}
