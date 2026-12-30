// test_metadata.cpp

#include <unity.h>
#include <string>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"

// --------------------------------------------------
// Helpers
// --------------------------------------------------
static void create_test_record_file(
    std::size_t complete_records,
    std::size_t trailing_bytes = 0
) {
    const auto header = make_test_header();

    write_test_bytes(
        first_path.c_str(), &header, sizeof(header)
    );

    FILE* file = std::fopen(first_path.c_str(), "ab");
    TEST_ASSERT_NOT_NULL(file);

    const ClimateReading reading {
        1234567890, 21.5f, 65.0f
    };

    for (std::size_t i = 0; i < complete_records; ++i) {
        TEST_ASSERT_EQUAL_UINT(
            sizeof(reading),
            std::fwrite(&reading, 1, sizeof(reading), file)
        );
    }

    for (std::size_t i = 0; i < trailing_bytes; ++i) {
        TEST_ASSERT_EQUAL_INT(0, std::fputc(0, file));
    }

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
}

template <typename T>
static void assert_metadata(
    const RecordStore<T>& store,
    std::size_t expected_size,
    std::size_t expected_count,
    bool expected_alignment
) {
    TEST_ASSERT_EQUAL_UINT_MESSAGE(
        expected_size,
        store.file_size(),
        "File size"
    );

    TEST_ASSERT_EQUAL_UINT_MESSAGE(
        expected_count,
        store.record_count(),
        "Record count"
    );

    TEST_ASSERT_EQUAL_MESSAGE(
        expected_alignment,
        store.is_aligned(),
        "Alignment"
    );
}
// --------------------------------------------------
// missing and incomplete files
// --------------------------------------------------
static void test_metadata_missing_file() {
    auto store = make_climate_store();

    assert_metadata(store, 0, 0, false);
}

static void test_metadata_directory() {
    RecordStore<ClimateReading> store(
        test_directory.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );

    assert_metadata(store, 0, 0, false);
}

static void test_metadata_empty_file() {
    create_test_file(first_path.c_str());

    auto store = make_climate_store();

    assert_metadata(store, 0, 0, false);
}

static void test_metadata_incomplete_header() {
    const auto header = make_test_header();
    auto store = make_climate_store();

    for (std::size_t size = 1;
         size < sizeof(header);
         ++size) {

        write_test_bytes(first_path.c_str(), &header, size);

        assert_metadata(store, size, 0, false);
    }
}


// --------------------------------------------------
// Complete files
// --------------------------------------------------
static void test_metadata_header_only() {
    auto store = make_climate_store();

    TEST_ASSERT_TRUE(store.create());

    assert_metadata(store, sizeof(RecordFileHeader), 0, true);
}

static void test_metadata_one_record() {
    create_test_record_file(1);

    auto store = make_climate_store();

    assert_metadata(
        store,
        sizeof(RecordFileHeader) + sizeof(ClimateReading),
        1,
        true
    );
}

static void test_metadata_multiple_records() {
    auto store = make_climate_store();

    for (std::size_t count = 2; count <= 10; ++count) {
        create_test_record_file(count);

        assert_metadata(
            store,
            sizeof(RecordFileHeader) +
                count * sizeof(ClimateReading),
            count,
            true
        );
    }
}


// --------------------------------------------------
// Partial records
// --------------------------------------------------
static void test_metadata_partial_record_only() {
    auto store = make_climate_store();

    for (std::size_t tail = 1;
         tail < sizeof(ClimateReading);
         ++tail) {

        create_test_record_file(0, tail);

        assert_metadata(
            store,
            sizeof(RecordFileHeader) + tail,
            0,
            false
        );
    }
}

static void test_metadata_partial_tail() {
    auto store = make_climate_store();

    constexpr std::size_t count = 3;

    for (std::size_t tail = 1;
         tail < sizeof(ClimateReading);
         ++tail) {

        create_test_record_file(count, tail);

        assert_metadata(
            store,
            sizeof(RecordFileHeader) +
                count * sizeof(ClimateReading) + tail,
            count,
            false
        );
    }
}

// --------------------------------------------------
// Behavioural tests
// --------------------------------------------------
static void test_metadata_external_changes() {
    auto store = make_climate_store();

    assert_metadata(store, 0, 0, false);

    create_test_record_file(2);

    assert_metadata(
        store,
        sizeof(RecordFileHeader) + 2 * sizeof(ClimateReading),
        2,
        true
    );

    create_test_record_file(5);

    assert_metadata(
        store,
        sizeof(RecordFileHeader) + 5 * sizeof(ClimateReading),
        5,
        true
    );

    TEST_ASSERT_TRUE(store.remove());

    assert_metadata(store, 0, 0, false);
}

static void test_metadata_different_record_type() {
    RecordStore<NoiseReading> store(
        first_path.c_str(),
        NOISE_RECORD_TYPE,
        NOISE_RECORD_VERSION
    );

    TEST_ASSERT_TRUE(store.create());

    const NoiseReading reading {1234567890, 65.0f};

    FILE* file = std::fopen(first_path.c_str(), "ab");
    TEST_ASSERT_NOT_NULL(file);

    for (int i = 0; i < 5; ++i) {
        TEST_ASSERT_EQUAL_UINT(
            sizeof(reading),
            std::fwrite(&reading, 1, sizeof(reading), file)
        );
    }

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

    assert_metadata(
        store,
        sizeof(RecordFileHeader) + 5 * sizeof(NoiseReading),
        5,
        true
    );
}

static void test_metadata_invalid_header() {
    auto header = make_test_header();
    header.magic = {'B', 'A', 'D', '!'};

    write_test_bytes(
        first_path.c_str(), &header, sizeof(header)
    );

    auto store = make_climate_store();

    // Structurally aligned, but not a valid RecordStore file.
    assert_metadata(store, sizeof(header), 0, true);
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_metadata_tests() {
    // missing and incomplete files
    RUN_TEST(test_metadata_missing_file);
    RUN_TEST(test_metadata_directory);
    RUN_TEST(test_metadata_empty_file);
    RUN_TEST(test_metadata_incomplete_header);

    // complete files
    RUN_TEST(test_metadata_header_only);
    RUN_TEST(test_metadata_one_record);
    RUN_TEST(test_metadata_multiple_records);

    // partial records
    RUN_TEST(test_metadata_partial_record_only);
    RUN_TEST(test_metadata_partial_tail);

    // behavioural tests
    RUN_TEST(test_metadata_external_changes);
    RUN_TEST(test_metadata_different_record_type);
    RUN_TEST(test_metadata_invalid_header);
}
