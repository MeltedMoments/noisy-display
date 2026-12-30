
#include <unity.h>

void run_construction_tests();
void run_file_lifecycle_tests();

// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    run_construction_tests();
    run_file_lifecycle_tests();

    return UNITY_END();
}


// #include <cstdint>
// #include <cstddef>
// #include <cstring>
// #include <string>
// #include <cstdio>
// #include <cstdlib>
// #include <sys/stat.h>
// #include <unistd.h>

// #include "storage/record_store.h"
// #include "storage/record_file_header.h"
// #include "logging/logger.h"

// struct ClimateReading {
//     uint32_t timestamp;
//     float temperature;
//     float humidity;
// };

// struct NoiseReading {
//     uint32_t timestamp;
//     float decibels;
// };

// static constexpr uint32_t CLIMATE_RECORD_TYPE = 1;
// static constexpr uint32_t NOISE_RECORD_TYPE = 2;

// static constexpr uint16_t CLIMATE_RECORD_VERSION = 1;
// static constexpr uint16_t NOISE_RECORD_VERSION = 2;

// static std::string test_directory;
// static std::string first_path;
// static std::string second_path;

// // Independent filesystem helpers
// static bool file_exists(const char* path) {
//     struct stat info {};
//     return ::stat(path, &info) == 0
//         && S_ISREG(info.st_mode);
// }

// static bool dir_exists(const char* path) {
//     struct stat info {};
//     return ::stat(path, &info) == 0
//         && S_ISDIR(info.st_mode);
// }

// static void create_test_file(const char* path) {
//     FILE* file = std::fopen(path, "wb");

//     TEST_ASSERT_NOT_NULL(file);
//     TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
// }

// static RecordFileHeader read_test_header(const char* path) {
//     RecordFileHeader header {};

//     FILE* file = std::fopen(path, "rb");
//     TEST_ASSERT_NOT_NULL(file);

//     const std::size_t bytes_read = std::fread(
//         &header, 1, sizeof(header), file
//     );

//     TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
//     TEST_ASSERT_EQUAL_UINT(sizeof(header), bytes_read);

//     return header;
// }

// static void write_test_bytes(
//     const char* path,
//     const void* data,
//     std::size_t count
// ) {
//     FILE* file = std::fopen(path, "wb");
//     TEST_ASSERT_NOT_NULL(file);

//     const std::size_t written =
//         std::fwrite(data, 1, count, file);

//     TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
//     TEST_ASSERT_EQUAL_UINT(count, written);
// }


// static RecordFileHeader make_test_header() {
//     RecordFileHeader header {};

//     header.magic = {'R', 'S', 'T', 'R'};
//     header.header_version = 1;
//     header.record_version = CLIMATE_RECORD_VERSION;
//     header.record_type = CLIMATE_RECORD_TYPE;
//     header.record_size = sizeof(ClimateReading);

//     return header;
// }


// static void assert_headers_equal(
//     const RecordFileHeader& expected,
//     const RecordFileHeader& actual
// ) {
//     TEST_ASSERT_EQUAL_MEMORY(
//         expected.magic.data(),
//         actual.magic.data(),
//         expected.magic.size()
//     );

//     TEST_ASSERT_EQUAL_UINT16(
//         expected.header_version, actual.header_version
//     );

//     TEST_ASSERT_EQUAL_UINT16(
//         expected.record_version, actual.record_version
//     );

//     TEST_ASSERT_EQUAL_UINT32(
//         expected.record_type, actual.record_type
//     );

//     TEST_ASSERT_EQUAL_UINT32(
//         expected.record_size, actual.record_size
//     );
// }

// static RecordStore<ClimateReading> make_climate_store() {
//     return RecordStore<ClimateReading>(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );
// }
// // Fixtures

// void setUp() {
//     char directory[] = "/tmp/record_store_test_XXXXXX";

//     char* result = ::mkdtemp(directory);
//     TEST_ASSERT_NOT_NULL(result);

//     test_directory = result;
//     first_path = test_directory + "/climate.bin";
//     second_path = test_directory + "/second.bin";
// }


// void tearDown() {
//     if (!test_directory.empty()) {
//         std::remove(first_path.c_str());
//         std::remove(second_path.c_str());

//         ::rmdir(test_directory.c_str());
//     }

//     test_directory.clear();
//     first_path.clear();
//     second_path.clear();
// }

// // --------------------------------
// // Test helpers
// // --------------------------------

// // --------------------------------------------------
// // Configuration
// // --------------------------------------------------
// static void test_path() {
//     RecordStore<ClimateReading> store(
//         "/climate.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_STRING(
//         "/climate.bin",
//         store.path()
//     );
// }

// static void test_record_type() {
//     RecordStore<ClimateReading> store(
//         "/climate.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_UINT32(
//         CLIMATE_RECORD_TYPE,
//         store.record_type()
//     );
// }

// static void test_record_version() {
//     RecordStore<ClimateReading> store(
//         "/climate.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_UINT16(
//         CLIMATE_RECORD_VERSION,
//         store.record_version()
//     );
// }

// static void test_climate_record_size() {
//     RecordStore<ClimateReading> store(
//         "/climate.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_UINT(
//         sizeof(ClimateReading),
//         store.record_size()
//     );
// }

// static void test_noise_record_size() {
//     RecordStore<NoiseReading> store(
//         "/noise.bin",
//         NOISE_RECORD_TYPE,
//         NOISE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_UINT(
//         sizeof(NoiseReading),
//         store.record_size()
//     );
// }

// static void test_nested_path() {
//     RecordStore<ClimateReading> store(
//         "/measurements/climate/history.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_STRING(
//         "/measurements/climate/history.bin",
//         store.path()
//     );
// }

// // --------------------------------------------------
// // Path ownership
// // --------------------------------------------------

// static void test_path_is_owned() {
//     char path[] = "/climate.bin";

//     RecordStore<ClimateReading> store(
//         path,
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     path[1] = 'X';

//     TEST_ASSERT_EQUAL_STRING(
//         "/climate.bin",
//         store.path()
//     );
// }

// static void test_path_from_temporary_string() {
//     RecordStore<ClimateReading> store(
//         std::string("/climate.bin").c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_STRING(
//         "/climate.bin",
//         store.path()
//     );
// }

// // --------------------------------------------------
// // Instance independence
// // --------------------------------------------------
// static void test_independent_paths() {
//     RecordStore<ClimateReading> first(
//         "/climate1.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     RecordStore<ClimateReading> second(
//         "/climate2.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_STRING(
//         "/climate1.bin",
//         first.path()
//     );

//     TEST_ASSERT_EQUAL_STRING(
//         "/climate2.bin",
//         second.path()
//     );
// }

// static void test_independent_configuration() {
//     RecordStore<ClimateReading> climate(
//         "/climate.bin",
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     RecordStore<NoiseReading> noise(
//         "/noise.bin",
//         NOISE_RECORD_TYPE,
//         NOISE_RECORD_VERSION
//     );

//     TEST_ASSERT_EQUAL_UINT32(
//         CLIMATE_RECORD_TYPE,
//         climate.record_type()
//     );

//     TEST_ASSERT_EQUAL_UINT32(
//         NOISE_RECORD_TYPE,
//         noise.record_type()
//     );

//     TEST_ASSERT_EQUAL_UINT16(
//         CLIMATE_RECORD_VERSION,
//         climate.record_version()
//     );

//     TEST_ASSERT_EQUAL_UINT16(
//         NOISE_RECORD_VERSION,
//         noise.record_version()
//     );

//     TEST_ASSERT_EQUAL_UINT(
//         sizeof(ClimateReading),
//         climate.record_size()
//     );

//     TEST_ASSERT_EQUAL_UINT(
//         sizeof(NoiseReading),
//         noise.record_size()
//     );
// }

// // --------------------------------------------------
// // Construction and filesystem side effects
// // --------------------------------------------------

// static void test_constructor_does_not_create_file() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(file_exists(first_path.c_str()));
// }

// // --------------------------------------------------
// // Existence
// // --------------------------------------------------

// static void test_exists_missing_file() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.exists());
// }

// static void test_exists_directory_not_file() {
//     RecordStore<ClimateReading> store(
//         test_directory.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.exists());
// }

// static void test_exists_existing_file() {
//     create_test_file(first_path.c_str());

//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(store.exists());
// }

// static void test_exists_reflects_external_changes() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.exists());

//     create_test_file(first_path.c_str());

//     TEST_ASSERT_TRUE(store.exists());

//     TEST_ASSERT_EQUAL_INT(
//         0,
//         std::remove(first_path.c_str())
//     );

//     TEST_ASSERT_FALSE(store.exists());
// }

// // --------------------------------------------------
// // Creation
// // --------------------------------------------------

// static void test_create_missing_file() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(store.create());
//     TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
//     TEST_ASSERT_TRUE(store.exists());
// }

// static void test_create_existing_file_fails() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(store.create());
//     TEST_ASSERT_FALSE(store.create());
//     TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
// }

// static void test_create_directory_not_file() {
//     RecordStore<ClimateReading> store(
//         test_directory.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.create());
//     TEST_ASSERT_TRUE(dir_exists(test_directory.c_str()));
// }

// static void test_create_preserves_existing_contents() {
//     const char original[] = "Existing file contents";

//     FILE* file = std::fopen(first_path.c_str(), "wb");
//     TEST_ASSERT_NOT_NULL(file);

//     std::size_t written = std::fwrite(
//         original, 1, sizeof(original), file
//     );

//     TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
//     TEST_ASSERT_EQUAL_UINT(sizeof(original), written);

//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.create());

//     char actual[sizeof(original)] {};

//     file = std::fopen(first_path.c_str(), "rb");
//     TEST_ASSERT_NOT_NULL(file);

//     std::size_t bytes_read = std::fread(
//         actual, 1, sizeof(actual), file
//     );

//     int next_byte = std::fgetc(file);

//     TEST_ASSERT_EQUAL_INT(0, std::fclose(file));

//     TEST_ASSERT_EQUAL_UINT(sizeof(original), bytes_read);

//     TEST_ASSERT_EQUAL_MEMORY(
//         original, actual, sizeof(original)
//     );

//     TEST_ASSERT_EQUAL_INT(EOF, next_byte);
// }


// static void test_create_missing_parent_directory() {
//     std::string invalid_path =
//         test_directory + "/missing/climate.bin";

//     RecordStore<ClimateReading> store(
//         invalid_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.create());
//     TEST_ASSERT_FALSE(store.exists());
// }


// // --------------------------------------------------
// // Removal
// // --------------------------------------------------

// static void test_remove_existing_file() {
//     create_test_file(first_path.c_str());

//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(store.remove());
//     TEST_ASSERT_FALSE(file_exists(first_path.c_str()));
//     TEST_ASSERT_FALSE(store.exists());
// }

// static void test_remove_missing_file() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.remove());
// }

// static void test_remove_twice() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(store.create());
//     TEST_ASSERT_TRUE(store.remove());
//     TEST_ASSERT_FALSE(store.remove());
// }

// static void test_remove_directory_not_file() {
//     RecordStore<ClimateReading> store(
//         test_directory.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_FALSE(store.remove());
//     TEST_ASSERT_TRUE(dir_exists(test_directory.c_str()));
// }

// // --------------------------------------------------
// // Lifecycle and instance independence
// // --------------------------------------------------

// static void test_recreate_after_removal() {
//     RecordStore<ClimateReading> store(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(store.create());
//     TEST_ASSERT_TRUE(store.remove());
//     TEST_ASSERT_TRUE(store.create());

//     TEST_ASSERT_TRUE(file_exists(first_path.c_str()));
// }

// static void test_file_operations_are_independent() {
//     RecordStore<ClimateReading> first(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     RecordStore<ClimateReading> second(
//         second_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(first.create());

//     TEST_ASSERT_TRUE(first.exists());
//     TEST_ASSERT_FALSE(second.exists());

//     TEST_ASSERT_TRUE(second.create());
//     TEST_ASSERT_TRUE(first.remove());

//     TEST_ASSERT_FALSE(first.exists());
//     TEST_ASSERT_TRUE(second.exists());
// }

// static void test_file_survives_object_destruction() {
//     {
//         RecordStore<ClimateReading> store(
//             first_path.c_str(),
//             CLIMATE_RECORD_TYPE,
//             CLIMATE_RECORD_VERSION
//         );

//         TEST_ASSERT_TRUE(store.create());
//     }

//     TEST_ASSERT_TRUE(file_exists(first_path.c_str()));

//     RecordStore<ClimateReading> reopened(
//         first_path.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(reopened.exists());
// }

// // --------------------------------------------------
// // Write header
// // --------------------------------------------------
// static void test_header_size() {
//     TEST_ASSERT_EQUAL_UINT(16, sizeof(RecordFileHeader));
// }

// static void test_create_writes_header_only() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     struct stat info {};

//     TEST_ASSERT_EQUAL_INT(
//         0, ::stat(first_path.c_str(), &info)
//     );

//     TEST_ASSERT_EQUAL_UINT(
//         sizeof(RecordFileHeader), info.st_size
//     );
// }

// static void test_header_magic() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     const auto header = read_test_header(store.path());

//     const char expected[] = {'R', 'S', 'T', 'R'};

//     TEST_ASSERT_EQUAL_MEMORY(
//         expected,
//         header.magic.data(),
//         sizeof(expected)
//     );
// }

// static void test_header_version() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     const auto header = read_test_header(store.path());

//     TEST_ASSERT_EQUAL_UINT16(1, header.header_version);
// }

// static void test_header_record_type() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     const auto header = read_test_header(store.path());

//     TEST_ASSERT_EQUAL_UINT32(
//         CLIMATE_RECORD_TYPE,
//         header.record_type
//     );
// }

// static void test_header_record_version() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     const auto header = read_test_header(store.path());

//     TEST_ASSERT_EQUAL_UINT16(
//         CLIMATE_RECORD_VERSION,
//         header.record_version
//     );
// }

// static void test_header_record_size() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     const auto header = read_test_header(store.path());

//     TEST_ASSERT_EQUAL_UINT32(
//         sizeof(ClimateReading),
//         header.record_size
//     );
// }

// static void test_header_different_record_type() {
//     RecordStore<NoiseReading> store(
//         first_path.c_str(),
//         NOISE_RECORD_TYPE,
//         NOISE_RECORD_VERSION
//     );

//     TEST_ASSERT_TRUE(store.create());

//     const auto header = read_test_header(store.path());

//     TEST_ASSERT_EQUAL_UINT32(
//         NOISE_RECORD_TYPE, header.record_type
//     );

//     TEST_ASSERT_EQUAL_UINT16(
//         NOISE_RECORD_VERSION, header.record_version
//     );

//     TEST_ASSERT_EQUAL_UINT32(
//         sizeof(NoiseReading), header.record_size
//     );
// }

// static void test_header_independent_configuration() {
//     RecordStore<ClimateReading> first(
//         first_path.c_str(), 100, 2
//     );

//     RecordStore<ClimateReading> second(
//         second_path.c_str(), 200, 3
//     );

//     TEST_ASSERT_TRUE(first.create());
//     TEST_ASSERT_TRUE(second.create());

//     const auto first_header = read_test_header(first.path());
//     const auto second_header = read_test_header(second.path());

//     TEST_ASSERT_EQUAL_UINT32(100, first_header.record_type);
//     TEST_ASSERT_EQUAL_UINT16(2, first_header.record_version);

//     TEST_ASSERT_EQUAL_UINT32(200, second_header.record_type);
//     TEST_ASSERT_EQUAL_UINT16(3, second_header.record_version);
// }

// static void test_recreate_writes_new_header() {
//     {
//         RecordStore<ClimateReading> store(
//             first_path.c_str(), 100, 1
//         );

//         TEST_ASSERT_TRUE(store.create());
//         TEST_ASSERT_TRUE(store.remove());
//     }

//     RecordStore<ClimateReading> store(
//         first_path.c_str(), 200, 2
//     );

//     TEST_ASSERT_TRUE(store.create());

//     const auto header = read_test_header(store.path());

//     TEST_ASSERT_EQUAL_UINT32(200, header.record_type);
//     TEST_ASSERT_EQUAL_UINT16(2, header.record_version);
// }

// // --------------------------------------------------
// // Successful read header
// // --------------------------------------------------
// static void test_read_created_header() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     RecordFileHeader actual {};

//     TEST_ASSERT_TRUE(store.read_header(actual));

//     assert_headers_equal(make_test_header(), actual);
// }

// static void test_read_independently_written_header() {
//     const auto expected = make_test_header();

//     write_test_bytes(
//         first_path.c_str(), &expected, sizeof(expected)
//     );

//     auto store = make_climate_store();

//     RecordFileHeader actual {};

//     TEST_ASSERT_TRUE(store.read_header(actual));
//     assert_headers_equal(expected, actual);
// }

// static void test_read_header_with_records() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     // Independently append a record.
//     const ClimateReading reading {
//         1234567890, 21.5f, 65.0f
//     };

//     FILE* file = std::fopen(first_path.c_str(), "ab");
//     TEST_ASSERT_NOT_NULL(file);

//     const std::size_t written =
//         std::fwrite(&reading, 1, sizeof(reading), file);

//     TEST_ASSERT_EQUAL_INT(0, std::fclose(file));
//     TEST_ASSERT_EQUAL_UINT(sizeof(reading), written);

//     RecordFileHeader actual {};

//     TEST_ASSERT_TRUE(store.read_header(actual));
//     assert_headers_equal(make_test_header(), actual);
// }

// static void test_read_header_repeatedly() {
//     auto store = make_climate_store();

//     TEST_ASSERT_TRUE(store.create());

//     for (int i = 0; i < 10; ++i) {
//         RecordFileHeader actual {};

//         TEST_ASSERT_TRUE(store.read_header(actual));
//         assert_headers_equal(make_test_header(), actual);
//     }
// }

// // --------------------------------------------------
// // Unsuccessful read header
// // --------------------------------------------------

// static void test_read_header_missing_file() {
//     auto store = make_climate_store();

//     RecordFileHeader actual {};

//     TEST_ASSERT_FALSE(store.read_header(actual));
// }

// static void test_read_header_empty_file() {
//     create_test_file(first_path.c_str());

//     auto store = make_climate_store();

//     RecordFileHeader actual {};

//     TEST_ASSERT_FALSE(store.read_header(actual));
// }

// static void test_read_header_incomplete() {
//     const auto expected = make_test_header();

//     auto store = make_climate_store();

//     // Test every possible incomplete header length.
//     for (std::size_t size = 1;
//          size < sizeof(RecordFileHeader);
//          ++size) {

//         write_test_bytes(
//             first_path.c_str(), &expected, size
//         );

//         RecordFileHeader actual {};

//         TEST_ASSERT_FALSE(store.read_header(actual));
//     }
// }

// static void test_read_header_directory() {
//     RecordStore<ClimateReading> store(
//         test_directory.c_str(),
//         CLIMATE_RECORD_TYPE,
//         CLIMATE_RECORD_VERSION
//     );

//     RecordFileHeader actual {};

//     TEST_ASSERT_FALSE(store.read_header(actual));
// }

// static void test_failed_read_preserves_output() {
//     const auto original = make_test_header();

//     RecordFileHeader incomplete = original;
//     incomplete.magic = {'X', 'X', 'X', 'X'};

//     write_test_bytes(
//         first_path.c_str(),
//         &incomplete,
//         sizeof(incomplete) - 1
//     );

//     auto store = make_climate_store();

//     RecordFileHeader actual = original;

//     TEST_ASSERT_FALSE(store.read_header(actual));

//     assert_headers_equal(original, actual);
// }

// static void test_failed_header_read_preserves_file() {
//     const auto expected = make_test_header();
//     const std::size_t size = sizeof(expected) - 1;

//     write_test_bytes(first_path.c_str(), &expected, size);

//     auto store = make_climate_store();
//     RecordFileHeader actual {};

//     TEST_ASSERT_FALSE(store.read_header(actual));
//     TEST_ASSERT_TRUE(file_exists(first_path.c_str()));

//     struct stat info {};
//     TEST_ASSERT_EQUAL_INT(0, ::stat(first_path.c_str(), &info));
//     TEST_ASSERT_EQUAL_UINT(size, info.st_size);
// }
// // --------------------------------------------------
// // read header without validation
// // --------------------------------------------------
// static void test_read_header_invalid_magic() {
//     auto expected = make_test_header();

//     expected.magic = {'B', 'A', 'D', '!'};

//     write_test_bytes(
//         first_path.c_str(), &expected, sizeof(expected)
//     );

//     auto store = make_climate_store();

//     RecordFileHeader actual {};

//     TEST_ASSERT_TRUE(store.read_header(actual));
//     assert_headers_equal(expected, actual);
// }

// static void test_read_header_incompatible_configuration() {
//     auto expected = make_test_header();

//     expected.header_version = 99;
//     expected.record_version = 98;
//     expected.record_type = 97;
//     expected.record_size = 96;

//     write_test_bytes(
//         first_path.c_str(), &expected, sizeof(expected)
//     );

//     auto store = make_climate_store();

//     RecordFileHeader actual {};

//     TEST_ASSERT_TRUE(store.read_header(actual));
//     assert_headers_equal(expected, actual);
// }

// // --------------------------------------------------
// // Test runner
// // --------------------------------------------------

// int main() {
//     UNITY_BEGIN();

//     // configuration
//     RUN_TEST(test_path);
//     RUN_TEST(test_record_type);
//     RUN_TEST(test_record_version);
//     RUN_TEST(test_climate_record_size);
//     RUN_TEST(test_noise_record_size);
//     RUN_TEST(test_nested_path);

//     // path ownership
//     RUN_TEST(test_path_is_owned);
//     RUN_TEST(test_path_from_temporary_string);

//     // instance independence
//     RUN_TEST(test_independent_paths);
//     RUN_TEST(test_independent_configuration);
    
//     // construction and filesystem side effects
//     RUN_TEST(test_constructor_does_not_create_file);

//     // existence
//     RUN_TEST(test_exists_missing_file);
//     RUN_TEST(test_exists_directory_not_file);
//     RUN_TEST(test_exists_existing_file);
//     RUN_TEST(test_exists_reflects_external_changes);
    
//     // creation
//     RUN_TEST(test_create_missing_file);
//     RUN_TEST(test_create_existing_file_fails);
//     RUN_TEST(test_create_directory_not_file);
//     RUN_TEST(test_create_preserves_existing_contents);
//     RUN_TEST(test_create_missing_parent_directory);

//     // removal
//     RUN_TEST(test_remove_existing_file);
//     RUN_TEST(test_remove_missing_file);
//     RUN_TEST(test_remove_twice);
//     RUN_TEST(test_remove_directory_not_file);

//     // lifecycle and instance independence
//     RUN_TEST(test_recreate_after_removal);
//     RUN_TEST(test_file_operations_are_independent);
//     RUN_TEST(test_file_survives_object_destruction);
    
//     // write header
//     RUN_TEST(test_header_size);
//     RUN_TEST(test_create_writes_header_only);
//     RUN_TEST(test_header_magic);
//     RUN_TEST(test_header_version);
//     RUN_TEST(test_header_record_type);
//     RUN_TEST(test_header_record_version);
//     RUN_TEST(test_header_record_size);
//     RUN_TEST(test_header_different_record_type);
//     RUN_TEST(test_header_independent_configuration);
//     RUN_TEST(test_recreate_writes_new_header);

//     // Successful read header
//     RUN_TEST(test_read_created_header);
//     RUN_TEST(test_read_independently_written_header);
//     RUN_TEST(test_read_header_with_records);
//     RUN_TEST(test_read_header_repeatedly);

//     // Unsuccessful read header
//     RUN_TEST(test_read_header_missing_file);
//     RUN_TEST(test_read_header_empty_file);
//     RUN_TEST(test_read_header_incomplete);
//     RUN_TEST(test_read_header_directory);
//     RUN_TEST(test_failed_read_preserves_output);
//     RUN_TEST(test_failed_header_read_preserves_file);

//     // read header without validation
//     RUN_TEST(test_read_header_invalid_magic);
//     RUN_TEST(test_read_header_incompatible_configuration);

//     return UNITY_END();
// }
