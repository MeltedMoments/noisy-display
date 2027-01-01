// test_read.cpp

#include <unity.h>
#include <cstdio>
#include <cstdint>
#include <vector>

#include "storage/record_store.h"
// #include "storage/record_file_header.h"
#include "record_store_fixture.h"

// --------------------------------------------------
// Helpers
// --------------------------------------------------
static void create_recovery_test_file(
    std::size_t complete_records,
    std::size_t trailing_bytes = 0
) {
    TEST_ASSERT_LESS_OR_EQUAL_UINT(
        3, complete_records
    );

    const auto header = make_test_header();

    FILE* file = std::fopen(first_path.c_str(), "wb");
    TEST_ASSERT_NOT_NULL(file);

    TEST_ASSERT_EQUAL_UINT(
        1, std::fwrite(&header, sizeof(header), 1, file)
    );

    TEST_ASSERT_EQUAL_UINT(
        complete_records,
        std::fwrite(
            readings,
            sizeof(ClimateReading),
            complete_records,
            file
        )
    );

    for (std::size_t i = 0; i < trailing_bytes; ++i) {
        TEST_ASSERT_NOT_EQUAL(EOF, std::fputc(0xAB, file));
    }

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
}

static std::vector<uint8_t> read_file_bytes() {
    FILE* file = std::fopen(first_path.c_str(), "rb");
    TEST_ASSERT_NOT_NULL(file);

    std::vector<uint8_t> bytes;

    int byte;
    while ((byte = std::fgetc(file)) != EOF) {
        bytes.push_back(static_cast<uint8_t>(byte));
    }

    TEST_ASSERT_EQUAL_INT(0, std::ferror(file));
    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    return bytes;
}

static void assert_successful_recovery(
    std::size_t complete_records,
    std::size_t trailing_bytes
) {
    create_recovery_test_file(
        complete_records, trailing_bytes
    );

    auto store = make_climate_store();

    const std::size_t expected_size =
        sizeof(RecordFileHeader)
        + complete_records * sizeof(ClimateReading);

    auto expected = read_file_bytes();
    expected.resize(expected_size);

    // Preconditions
    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_FALSE(store.is_aligned());
    TEST_ASSERT_EQUAL_UINT(
        expected_size + trailing_bytes,
        store.file_size()
    );

    // Recovery
    TEST_ASSERT_TRUE(store.recover());

    // Postconditions
    TEST_ASSERT_TRUE(store.exists());
    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_TRUE(store.is_aligned());
    TEST_ASSERT_EQUAL_UINT(
        complete_records, store.record_count()
    );
    TEST_ASSERT_EQUAL_UINT(
        expected_size, store.file_size()
    );

    // Header and complete records must be unchanged.
    TEST_ASSERT_TRUE(expected == read_file_bytes());
}

static void assert_recovery_rejected() {
    auto store = make_climate_store();

    const auto before = read_file_bytes();

    TEST_ASSERT_FALSE(store.recover());

    TEST_ASSERT_TRUE(store.exists());
    TEST_ASSERT_TRUE(before == read_file_bytes());
}

static void assert_incompatible_header_rejected(
    const RecordFileHeader& header
) {
    create_recovery_test_file(3, 5);

    FILE* file = std::fopen(first_path.c_str(), "r+b");
    TEST_ASSERT_NOT_NULL(file);

    TEST_ASSERT_EQUAL_UINT(
        1, std::fwrite(&header, sizeof(header), 1, file)
    );

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    auto store = make_climate_store();

    TEST_ASSERT_FALSE(store.is_header_valid());
    TEST_ASSERT_FALSE(store.is_aligned());

    assert_recovery_rejected();
}
// --------------------------------------------------
// Already valid files
// --------------------------------------------------
static void test_recover_header_only() {
    create_recovery_test_file(0);

    auto store = make_climate_store();
    const auto before = read_file_bytes();

    TEST_ASSERT_TRUE(store.recover());

    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_TRUE(store.is_aligned());
    TEST_ASSERT_EQUAL_UINT(0, store.record_count());
    TEST_ASSERT_EQUAL_UINT(sizeof(RecordFileHeader),
                           store.file_size());

    TEST_ASSERT_TRUE(before == read_file_bytes());
}


static void test_recover_aligned_file() {
    create_recovery_test_file(3);

    auto store = make_climate_store();
    const auto before = read_file_bytes();

    TEST_ASSERT_TRUE(store.recover());

    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_TRUE(store.is_aligned());
    TEST_ASSERT_EQUAL_UINT(3, store.record_count());

    TEST_ASSERT_TRUE(before == read_file_bytes());
}

// --------------------------------------------------
// Incomplete records
// --------------------------------------------------
static void test_recover_partial_record() {
    assert_successful_recovery(3, 5);
}


static void test_recover_partial_first_record() {
    assert_successful_recovery(0, 5);
}


static void test_recover_one_trailing_byte() {
    assert_successful_recovery(3, 1);
}


static void test_recover_almost_complete_record() {
    assert_successful_recovery(
        3, sizeof(ClimateReading) - 1
    );
}

static void test_recover_all_partial_lengths() {
    for (std::size_t bytes = 1;
         bytes < sizeof(ClimateReading);
         ++bytes) {

        assert_successful_recovery(3, bytes);
    }
}

// --------------------------------------------------
// Idempotence
// --------------------------------------------------
static void test_recover_twice() {
    create_recovery_test_file(3, 5);

    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.recover());

    const auto recovered = read_file_bytes();

    TEST_ASSERT_TRUE(store.recover());

    TEST_ASSERT_TRUE(store.is_aligned());
    TEST_ASSERT_EQUAL_UINT(3, store.record_count());
    TEST_ASSERT_TRUE(recovered == read_file_bytes());
}

// --------------------------------------------------
// Invalid files
// --------------------------------------------------
static void test_recover_missing_file() {
    auto store = make_climate_store();

    TEST_ASSERT_FALSE(store.exists());
    TEST_ASSERT_FALSE(store.recover());
    TEST_ASSERT_FALSE(store.exists());
}


static void test_recover_empty_file() {
    FILE* file = std::fopen(first_path.c_str(), "wb");
    TEST_ASSERT_NOT_NULL(file);
    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    assert_recovery_rejected();
}


static void test_recover_incomplete_header() {
    const auto header = make_test_header();

    write_test_bytes(
        first_path.c_str(),
        &header,
        sizeof(header) - 1
    );

    assert_recovery_rejected();
}


static void test_recover_directory() {
    RecordStore<ClimateReading> store{
        test_directory.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    };

    TEST_ASSERT_FALSE(store.recover());
}

// --------------------------------------------------
// Incompatible header
// --------------------------------------------------
static void test_recover_wrong_magic() {
    auto header = make_test_header();
    header.magic[0] = 'X';

    assert_incompatible_header_rejected(header);
}


static void test_recover_wrong_header_version() {
    auto header = make_test_header();
    ++header.header_version;

    assert_incompatible_header_rejected(header);
}


static void test_recover_wrong_record_version() {
    auto header = make_test_header();
    ++header.record_version;

    assert_incompatible_header_rejected(header);
}


static void test_recover_wrong_record_type() {
    auto header = make_test_header();
    ++header.record_type;

    assert_incompatible_header_rejected(header);
}


static void test_recover_wrong_record_size() {
    auto header = make_test_header();
    ++header.record_size;

    assert_incompatible_header_rejected(header);
}

// --------------------------------------------------
// Append after recovery
// --------------------------------------------------
static void test_append_after_recovery() {
    create_recovery_test_file(2, 5);

    auto store = make_climate_store();

    TEST_ASSERT_FALSE(store.append(readings[2]));

    TEST_ASSERT_TRUE(store.recover());

    TEST_ASSERT_TRUE(store.append(readings[2]));

    TEST_ASSERT_TRUE(store.is_aligned());
    TEST_ASSERT_EQUAL_UINT(3, store.record_count());

    ClimateReading actual[3] {};

    TEST_ASSERT_EQUAL_INT(3, store.first(actual, 3));

    for (std::size_t i = 0; i < 3; ++i) {
        TEST_ASSERT_EQUAL_UINT32(
            readings[i].timestamp,
            actual[i].timestamp
        );

        TEST_ASSERT_EQUAL_FLOAT(
            readings[i].temperature,
            actual[i].temperature
        );

        TEST_ASSERT_EQUAL_FLOAT(
            readings[i].humidity,
            actual[i].humidity
        );
    }
}

// --------------------------------------------------
// Header validation before alignment check
// --------------------------------------------------
static void test_recover_aligned_invalid_header() {
    create_recovery_test_file(3);

    auto header = make_test_header();
    ++header.record_version;

    FILE* file = std::fopen(first_path.c_str(), "r+b");
    TEST_ASSERT_NOT_NULL(file);

    TEST_ASSERT_EQUAL_UINT(
        1, std::fwrite(&header, sizeof(header), 1, file)
    );

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.is_aligned());
    TEST_ASSERT_FALSE(store.is_header_valid());

    assert_recovery_rejected();
}

static void test_recover_invalid_header_only() {
    auto header = make_test_header();
    header.magic[0] = 'X';

    write_test_bytes(
        first_path.c_str(),
        &header,
        sizeof(header)
    );

    assert_recovery_rejected();
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_recovery_tests() {    
    // Alread valid files
    RUN_TEST(test_recover_header_only);
    RUN_TEST(test_recover_aligned_file);

    // incomplete records
    RUN_TEST(test_recover_partial_record);
    RUN_TEST(test_recover_partial_first_record);
    RUN_TEST(test_recover_one_trailing_byte);
    RUN_TEST(test_recover_almost_complete_record);
    RUN_TEST(test_recover_all_partial_lengths);
    
    // idempotence
    RUN_TEST(test_recover_twice);

    // invalid files
    RUN_TEST(test_recover_missing_file);
    RUN_TEST(test_recover_empty_file);
    RUN_TEST(test_recover_incomplete_header);
    RUN_TEST(test_recover_directory);
    
    // incompatible header
    RUN_TEST(test_recover_wrong_magic);
    RUN_TEST(test_recover_wrong_header_version);
    RUN_TEST(test_recover_wrong_record_version);
    RUN_TEST(test_recover_wrong_record_type);
    RUN_TEST(test_recover_wrong_record_size);

    // append after recovery
    RUN_TEST(test_append_after_recovery);

    // Header validation before alignment check
    RUN_TEST(test_recover_aligned_invalid_header);
    RUN_TEST(test_recover_invalid_header_only);
}
