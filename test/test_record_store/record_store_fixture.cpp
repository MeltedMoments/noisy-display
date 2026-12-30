// record_store_fixture.cpp

#include <unity.h>
#include <cstdint>
#include <string>
#include <sys/stat.h>

#include "storage/record_store.h"
#include "storage/record_file_header.h"
#include "record_store_fixture.h"

std::string test_directory;
std::string first_path;
std::string second_path;

// Independent filesystem helpers
bool file_exists(const char* path) {
    struct stat info {};
    return ::stat(path, &info) == 0
        && S_ISREG(info.st_mode);
}

bool dir_exists(const char* path) {
    struct stat info {};
    return ::stat(path, &info) == 0
        && S_ISDIR(info.st_mode);
}

void create_test_file(const char* path) {
    FILE* file = std::fopen(path, "wb");

    TEST_ASSERT_NOT_NULL(file);
    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
}

RecordFileHeader read_test_header(const char* path) {
    RecordFileHeader header {};

    FILE* file = std::fopen(path, "rb");
    TEST_ASSERT_NOT_NULL(file);

    const std::size_t bytes_read = std::fread(
        &header, 1, sizeof(header), file
    );

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
    TEST_ASSERT_EQUAL_UINT(sizeof(header), bytes_read);

    return header;
}

void write_test_bytes(
    const char* path,
    const void* data,
    std::size_t count
) {
    FILE* file = std::fopen(path, "wb");
    TEST_ASSERT_NOT_NULL(file);

    const std::size_t written =
        std::fwrite(data, 1, count, file);

    TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
    TEST_ASSERT_EQUAL_UINT(count, written);
}

RecordFileHeader make_test_header() {
    RecordFileHeader header {};

    header.magic = {'R', 'S', 'T', 'R'};
    header.header_version = 1;
    header.record_version = CLIMATE_RECORD_VERSION;
    header.record_type = CLIMATE_RECORD_TYPE;
    header.record_size = sizeof(ClimateReading);

    return header;
}

void assert_headers_equal(
    const RecordFileHeader& expected,
    const RecordFileHeader& actual
) {
    TEST_ASSERT_EQUAL_MEMORY(
        expected.magic.data(),
        actual.magic.data(),
        expected.magic.size()
    );

    TEST_ASSERT_EQUAL_UINT16(
        expected.header_version, actual.header_version
    );

    TEST_ASSERT_EQUAL_UINT16(
        expected.record_version, actual.record_version
    );

    TEST_ASSERT_EQUAL_UINT32(
        expected.record_type, actual.record_type
    );

    TEST_ASSERT_EQUAL_UINT32(
        expected.record_size, actual.record_size
    );
}

RecordStore<ClimateReading> make_climate_store() {
    return RecordStore<ClimateReading>(
        first_path.c_str(),
        CLIMATE_RECORD_TYPE,
        CLIMATE_RECORD_VERSION
    );
}

void create_test_record_file(
    std::size_t complete_records,
    std::size_t trailing_bytes = 0
) {
    const auto header = make_test_header();

    write_test_bytes(
        first_path.c_str(),
        &header,
        sizeof(header)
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

