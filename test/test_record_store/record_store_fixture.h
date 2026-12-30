// record_store_fixture.h

#include <unity.h>
#include <cstdint>
#include <string>
#include <sys/stat.h>

#include "storage/record_store.h"
#include "storage/record_file_header.h"

inline constexpr uint32_t CLIMATE_RECORD_TYPE = 1;
inline constexpr uint32_t NOISE_RECORD_TYPE = 2;

inline constexpr uint16_t CLIMATE_RECORD_VERSION = 1;
inline constexpr uint16_t NOISE_RECORD_VERSION = 2;

struct ClimateReading {
    uint32_t timestamp;
    float temperature;
    float humidity;
};

struct NoiseReading {
    uint32_t timestamp;
    float decibels;
};


extern std::string test_directory;
extern std::string first_path;
extern std::string second_path;

// Independent filesystem helpers
bool file_exists(const char* path);
bool dir_exists(const char* path);
void create_test_file(const char* path);
RecordFileHeader read_test_header(const char* path);

void write_test_bytes(const char* path, const void* data, std::size_t count);
RecordFileHeader make_test_header();


void assert_headers_equal(const RecordFileHeader& expected, const RecordFileHeader& actual);
RecordStore<ClimateReading> make_climate_store();

void setUp();
void tearDown();
