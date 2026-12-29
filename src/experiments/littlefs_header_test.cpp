#include <Arduino.h>
#include <cstdio>
#include <array>
#include <cinttypes>
#include <cerrno>
#include <cstring>
#include <unistd.h>
#include <sys/stat.h>
#include "LittleFS.h"
#include "utilities/heartbeat.h"
#include "services/littlefs_service.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "LittleFSTest";    // Logging

static const char CLIMATE_BIN[] = "/climate.bin";

// this belongs where ClimateReading is defined
static constexpr uint32_t CLIMATE_RECORD_VERSION = 1;
// this is owned by, and internal to, the Storage module, 
static constexpr uint32_t RECORD_HEADER_VERSION = 1;

enum class RecordType : uint32_t {
    UNKNOWN = 0,
    CLIMATE = 1,
    NOISE   = 2,
    ENERGY  = 3
};

struct ClimateReading {
    uint32_t timestamp;
    float temperature;
    float humidity;
};
static_assert(
    sizeof(ClimateReading) == 12,
    "Unexpected ClimateReading size"
);

struct RecordFileHeader {
    // char magic[4];
    std::array<char, 4> magic;
    uint16_t header_version;        // determined by and internal to storage module
    uint16_t record_version;        // determined by app using storage module 
    uint32_t record_type;
    uint32_t record_size;
};
static_assert(
    sizeof(RecordFileHeader) == 16,
    "Unexpected RecordFileHeader size"
);

std::array<char, 4> MAGIC {'R', 'S', 'T', 'R'};

RecordFileHeader climate_header {
    MAGIC,
    // {'R', 'S', 'T', 'R'},
    RECORD_HEADER_VERSION,
    CLIMATE_RECORD_VERSION,
    static_cast<uint32_t>(RecordType::CLIMATE),
    sizeof(ClimateReading)
};

ClimateReading readings[] = {
    {1797496466, 19.48, 57.63},
    {1797496481, 19.49, 56.98},
    {1797496496, 19.49, 57.35},
};

ClimateReading extra_readings[] = {
    {1797496541, 19.47, 57.51},
    {1797496556, 19.48, 57.98},
};

ClimateReading single_reading[] = {
    {1797496631, 19.51, 58.61},
};

// ------------------------------
// Helpers
// ------------------------------
static const char* true_false(bool testme) {
    return testme ? "true" : "false";
}

static bool open_file(File& file, const char* filename, const char* mode, bool create = false) {
    file = LittleFS.open(filename, mode, create);
    if (!file) {
        log_error(TAG, "Could not open %s in '%s' mode", filename, mode);
        return false;
    }
    return true;
}

// POSIX, so without needing to open the file first
// needs to return the file size, not just print it
static std::size_t file_size(const char* path = "/littlefs/climate.bin") {
    struct stat info {};

    if (::stat(path, &info) != 0) {
        log_error(TAG, "Could not get file size");
        return 0;   // not ideal?
    }
    return static_cast<std::size_t>(info.st_size);
}

static bool is_aligned(const char* filename) {
    size_t filesize = file_size();
    return (filesize - sizeof(climate_header)) % climate_header.record_size == 0;
}


// static bool repair_file(const char* path) {
//     const size_t filesize = file_size();
//     const size_t remainder = filesize % sizeof(ClimateReading);
//     if (remainder > 0) {
//         const size_t valid_size = filesize - remainder;
//         if (::truncate("/littlefs/climate.bin", valid_size) != 0) {
//             log_error(TAG, "Truncate failed: %s", std::strerror(errno));
//             return false;
//         }
//     }
//     log_info(TAG, "Repaired %s, removed %zu bytes", path, remainder);
//     return true;
// }

// ------------------------------
// Experiments
// ------------------------------
// ------------------------
// -- binary file helpers
// ------------------------
static bool write_header(File& file, const RecordFileHeader& header) {
    if (!file.seek(0)) {
        log_error(TAG, "Write header seek failed ");
        return false;
    }

    size_t bytes_written = file.write(
        reinterpret_cast<const uint8_t *>(&header), 
        sizeof(header)
    );

    if (bytes_written != sizeof(header)) {
        log_error(TAG, "Incomplete write, bytes written %zu, should be %zu", 
            bytes_written,
            sizeof(header)
        );
        return false;
    }
    return true;

}

static bool read_header(File& file, RecordFileHeader& header) {
    if (!file.seek(0)) {
        log_error(TAG, "Write header seek failed ");
        return false;
    }
    size_t bytes_read = file.read(
        reinterpret_cast<uint8_t *>(&header), 
        sizeof(header)
    );
    if (bytes_read != sizeof(header)) {
        log_error(TAG, "Incomplete header record, bytes read %zu, should be %zu", bytes_read, sizeof(header));
        return false;
    }
    return true;
}

static void log_validation_error(const char* msg, uint32_t expected, uint32_t actual){
    log_error(TAG, "%s, expected %" PRIu32 ", actual %" PRIu32,
        msg, expected, actual);
    // log_error(TAG, "File header version incompatible, expected %" PRIu32 
    //     ", actual %" PRIu32,
    //     RECORD_HEADER_VERSION, header.header_version);
}
    
static bool is_header_valid(
    File& file, 
    std::array<char, 4> magic,
    uint16_t record_version,
    uint32_t record_type,
    uint32_t record_size
) {
    RecordFileHeader header {};
    if (!read_header(file, header)) {
        return false;
    }

    if (header.magic != magic) {
        log_error(TAG, "Invalid record file signature");
        return false;
    }

    if (header.header_version != RECORD_HEADER_VERSION) {
        log_error(TAG, "File header version incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            RECORD_HEADER_VERSION, header.header_version);
        return false;
    }

    if (header.record_version != record_version) {
        log_error(TAG, "File record version incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            record_version, header.record_version);
        return false;
    }

    if (header.record_type != record_type) {
        log_error(TAG, "RecordType incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            record_type, header.record_type);
        return false;
    }

    if (header.record_size != record_size) {
        log_error(TAG, "Record size incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            record_size, header.record_size);
        return false;
    }

    return true;
}

static bool write_row(File& log, const ClimateReading& row) {
    // const char* filename = CLIMATE_BIN;
    size_t bytes_written = log.write(
        reinterpret_cast<const uint8_t *>(&row), 
        sizeof(row)
    );
    if (bytes_written != sizeof(row)) {
        log_error(TAG, "Incomplete write, bytes written %zu, should be %zu",
            bytes_written, sizeof(row)
        );
        return false;
    }
    return true;
}

// return number of rows written 
template <size_t N>
static size_t write_rows(File& log, const ClimateReading (&readings)[N]) {
    size_t count = 0;
    for (const auto& row : readings) {
        if (!write_row(log, row)) {
            return count;
        }
        ++count;
    }
    return count;
}

static bool read_row(File& log, ClimateReading& row) {
    const char* filename = CLIMATE_BIN;
    size_t bytes_read = log.read(
        reinterpret_cast<uint8_t *>(&row), 
        sizeof(row)
    );
    if (bytes_read != sizeof(row)) {
        log_error(TAG, "Incomplete record in %s, bytes read %zu, should be %zu", filename, bytes_read, sizeof(row));
        return false;
    }
    return true;
}


static std::size_t record_count(File& log) {
    std::size_t file_size = log.size();
    return file_size - sizeof(climate_header) / climate_header.record_size;
    // return file_size / sizeof(ClimateReading);
}

// NOTE WELL: caller is responsible for supplying a non-negative start_index
template <size_t N>
static std::size_t read_samples(
    File& log,
    std::size_t start_index,
    ClimateReading (&readings)[N],
    std::size_t count = N
) {
    std::size_t read_records = 0;

    log_info(TAG, "start-index: %zu count %zu", start_index, count);
    // check the start-index is reasonable; also, later need to account for header
    // huh? can't call record_count(log)  need to figure this out later
    std::size_t file_size = log.size();
    std::size_t records = file_size - sizeof(climate_header) / sizeof(ClimateReading);

    // std::size_t records = record_count(log);
    if (start_index > records) {
        log_error(TAG, "Start index %zu larger than record count %zu", start_index, records);
        return read_records;
    }

    // Position the file pointer, first skip the header
    // make seek into a function !!
    const std::size_t offset = sizeof(climate_header) + start_index * sizeof(ClimateReading);
    if (!log.seek(offset)) {
        log_error(TAG, "Seek failed, offset %zu", offset);
        return read_records;
    }

    // read the records into the supplied array
    std::size_t how_many = std::min(count, N);
    for (std::size_t i = 0; i < how_many; i++) {
        if (!log.available()) {
            // probably ran out of records, but let caller deal with it
            return read_records;
        }

        ClimateReading row {};
        if (!read_row(log, row)) {
            return read_records;
        }

        readings[i] = row;
        ++read_records;
    }
    return read_records;
}


template <size_t N>
static void display_samples(const ClimateReading (&readings)[N], std::size_t count = N) {
    std::size_t how_many = std::min(count, N);
    for (std::size_t i = 0; i < how_many; i++) {
        log_info(TAG, "Timestamp: %u, temperature: %.2f, humidity %.2f",
            readings[i].timestamp,
            readings[i].temperature,
            readings[i].humidity
        );
    }
}

static void create_persistence_file() {
    log_info(TAG, "--- Create persisted file ---");
    const char* filename = CLIMATE_BIN;
    File log {};

    if (!open_file(log, filename, "w", true)) {
        return;
    }

    // Write the header
    if (!write_header(log, climate_header)) {
        return;
    }
    
    // Write some data
    std::size_t count = write_rows(log, readings);
    count += write_rows(log, extra_readings);
    count += write_rows(log, single_reading);
    log.close();
    log_info(TAG, "Wrote %zu records to %s size %zu", count, filename, file_size());
}

static void read_persisted_file() {
    log_info(TAG, "--- Read persisted file ---");

    const char* filename = CLIMATE_BIN;
    File log {};
    if (!open_file(log, filename, "r")) {
        return;
    }

    // Read the whole file
    ClimateReading samples[10] {};
    size_t count = read_samples(log, 0, samples);
    // size_t file_size = log.size();
    log.close();
    display_samples(samples, count);

    const bool aligned = is_aligned(filename);
    log_info(TAG, "Read total of %zu records from %s", count, filename);
    // log_info(TAG, "Size %s: %zu bytes", filename, file_size);
    log_info(TAG, "The file %s is aligned: %s %zu bytes", filename, true_false(aligned), file_size());
}

static void file_header_validation() {
    log_info(TAG, "--- File header experiments ---");
    const char* filename = CLIMATE_BIN;
    File log {};
    if (!open_file(log, filename, "r")) {
        return;
    }

    bool is_valid = is_header_valid(
        log, 
        MAGIC, 
        RECORD_HEADER_VERSION,
        static_cast<uint32_t>(RecordType::CLIMATE),
        sizeof(ClimateReading)
    );
    log_info(TAG, "The header of file %s is valid: %s", filename, true_false(is_valid));

    is_valid = is_header_valid(
        log, 
        MAGIC, 
        RECORD_HEADER_VERSION,
        static_cast<uint32_t>(RecordType::NOISE),
        sizeof(ClimateReading)
    );
    log_info(TAG, "The header of file %s is valid: %s", filename, true_false(is_valid));

    is_valid = is_header_valid(
        log, 
        {'R', 'S', 'T', 'X'}, 
        RECORD_HEADER_VERSION,
        static_cast<uint32_t>(RecordType::CLIMATE),
        sizeof(ClimateReading)
    );
    log_info(TAG, "The header of file %s is valid: %s", filename, true_false(is_valid));

    log.close();
}

static void empty_file() {
    log_info(TAG, "--- Empty file ---");
    const char* filename = "/empty.bin";

    // Create a file with only the header
    // const char* filename = "/empty.bin";
    File file = LittleFS.open(filename, "w", true);
    if (!file) {
        log_error(TAG, "Could not open %s in write mode", filename);
        return;
    }
    file.close();

    if (!open_file(file, filename, "r")) {
        return;
    }

    bool is_valid = is_header_valid(
        file, 
        MAGIC, 
        RECORD_HEADER_VERSION,
        static_cast<uint32_t>(RecordType::CLIMATE),
        sizeof(ClimateReading)
    );
    log_info(TAG, "The header of file %s is valid: %s", filename, true_false(is_valid));

    file.close();
}

static void header_no_records() {
    log_info(TAG, "--- Header without records ---");
    const char* filename = "/empty.bin";

    // Create a file with only the header
    // const char* filename = "/empty.bin";
    File file = LittleFS.open(filename, "w", true);
    if (!file) {
        log_error(TAG, "Could not open %s in write mode", filename);
        return;
    }
    write_header(file, climate_header);
    file.close();

    if (!open_file(file, filename, "r")) {
        return;
    }

    bool is_valid = is_header_valid(
        file, 
        MAGIC, 
        RECORD_HEADER_VERSION,
        static_cast<uint32_t>(RecordType::CLIMATE),
        sizeof(ClimateReading)
    );
    log_info(TAG, "The header of file %s is valid: %s", filename, true_false(is_valid));

    file.close();
}

void setup() {
    Serial.begin(115200);
    set_log_level("Heartbeat", LogLevel::NONE);
    setup_heartbeat();
    delay(5000);
    
    log_info(TAG, "Hello, mounting file system");
    if (!LittleFS.begin(false)){
      log_error(TAG, "An Error has occurred while mounting LittleFS");
      return;
    }

    create_persistence_file();
    read_persisted_file();
    file_header_validation();
    empty_file();
    header_no_records();

    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}