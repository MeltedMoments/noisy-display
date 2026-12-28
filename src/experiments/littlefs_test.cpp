#include <Arduino.h>
#include <cstdio>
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

static const char FILENAME[] = "/test.txt";
static const char NEW_FILENAME[] = "/was_test.txt";
static const char CLIMATE_BIN[] = "/climate.bin";

struct ClimateReading {
    uint32_t timestamp;
    float temperature;
    float humidity;
};
static_assert(
    sizeof(ClimateReading) == 12,
    "Unexpected ClimateReading size"
);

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
static bool open_file(File& file, const char* filename, const char* mode, bool create = false) {
    // const char* filename = "/empty.bin";
    file = LittleFS.open(filename, mode, create);
    if (!file) {
        log_error(TAG, "Could not open %s in '%s' mode", filename, mode);
        return false;
    }
    return true;
}

static bool is_aligned(const char* filename) {
    File file {};
    if (! open_file(file, filename, "r")) {
        return false;
    }
    size_t file_size = file.size();
    file.close();
    return file_size % sizeof(ClimateReading) == 0;
}

// static bool repair_file(const char* path) {
//     // int truncate(const char *, off_t __length);
//     File file {};
//     if (!open_file(file, path, "r")) {
//         return false;
//     }
//     const size_t file_size = file.size();
//     const size_t remainder = file_size % sizeof(ClimateReading);
//     if (remainder > 0) {
//         const size_t valid_size = file_size - remainder;
//         if (::truncate("/littlefs/climate.bin", valid_size) != 0) {
//         // if (truncate(path, valid_size) != 0) {
//             log_error(TAG, "Truncate failed: %s", std::strerror(errno));
//             return false;
//         }
//     }
//     file.close();
//     log_info(TAG, "Repaired %s, removed %zu bytes", path, remainder);
//     return true;
// }
// POSIX, so without needing to open the file first
// needs to return the file size, not just print it
static std::size_t file_size() {
    struct stat info {};

    if (::stat("/littlefs/climate.bin", &info) != 0) {
        log_error(TAG, "Could not get file size");
        return 0;   // not ideal?
        // log_info(TAG, "File size: %zu",
        //     static_cast<std::size_t>(info.st_size));
    }
    return static_cast<std::size_t>(info.st_size);
}


static bool repair_file(const char* path) {
    // int truncate(const char *, off_t __length);
    // File file {};
    // if (!open_file(file, path, "r")) {
    //     return false;
    // }
    const size_t filesize = file_size();
    const size_t remainder = filesize % sizeof(ClimateReading);
    if (remainder > 0) {
        const size_t valid_size = filesize - remainder;
        if (::truncate("/littlefs/climate.bin", valid_size) != 0) {
        // if (truncate(path, valid_size) != 0) {
            log_error(TAG, "Truncate failed: %s", std::strerror(errno));
            return false;
        }
    }
    // file.close();
    log_info(TAG, "Repaired %s, removed %zu bytes", path, remainder);
    return true;
}

// ------------------------------
// Experiments
// ------------------------------
static void write_file_test() {
    // create file if not found
    File file {};
    if (! open_file(file, FILENAME, "w", true)) {
        return;
    }
    
    file.println("Hello Jennie");
    file.close();
}


static void append_file_test() {
    // open for append, don't create if not found (error)
    File file {};
    if (!open_file(file, FILENAME, "a")) {
        return;
    }
    
    file.println("Second line from me");
    file.println("This is the third line and a very nice line it is too");
    file.println("This is the fourth line and a very nice line it is too. This is the fourth line and a very nice line it is too. This is the fourth line and a very nice line it is too. ");
    file.println("5th line from me");
    file.close();
}


static void read_file_test_bytes() {
    File file = LittleFS.open(FILENAME, "r");
    if (!file) {
        log_error(TAG, "Failed to open file %s", FILENAME);
        return;
    }
    
    log_info(TAG, "File %s contents:", FILENAME);
    while (file.available()){
        Serial.write(file.read());
    }
    file.close();
}


static void read_file_test_dynamic() {
    File file = LittleFS.open(FILENAME, "r");
    if (!file) {
        log_error(TAG, "Failed to open file %s", FILENAME);
        return;
    }
    
    log_info(TAG, "File %s contents:", FILENAME);
    while (file.available()) {
      String line = file.readStringUntil('\n');
      Serial.println(line);
    }
    file.close();
}


static void read_file_test_buffer(const char* filename = FILENAME) {
    File file = LittleFS.open(filename, "r");
    if (!file) {
        log_error(TAG, "Failed to open file %s", filename);
        return;
    }
    
    log_info(TAG, "File %s contents:", filename);
    uint8_t buffer[128];    
    while (file.available()) {
        size_t bytes_read = file.read(buffer, sizeof(buffer));
        if (bytes_read == 0) {
            break;
        }
        Serial.write(buffer, bytes_read);
    }
    file.close();
}

static const char* true_false(bool testme) {
    return testme ? "true" : "false";
}

static void rename_file_test() {
    const char NEW_FILENAME[] = "/was_test.txt";
    if (LittleFS.rename(FILENAME, NEW_FILENAME)) {
        log_info(TAG, "Renamed from %s to %s", FILENAME, NEW_FILENAME);
        log_info(TAG, "%s exists? %s", FILENAME, true_false(LittleFS.exists(FILENAME)));
        log_info(TAG, "%s exists? %s", NEW_FILENAME, true_false(LittleFS.exists(NEW_FILENAME)));
    } else {
        log_error(TAG, "Could not rename file from %s to %s", FILENAME, NEW_FILENAME);
    }
}

static void delete_test_files() {
    if (LittleFS.exists(FILENAME)) {
        LittleFS.remove(FILENAME);
    }

    if (LittleFS.exists(NEW_FILENAME)) {
        LittleFS.remove(NEW_FILENAME);
    }
}

static void fundamental_experiments() {
    delete_test_files();
    
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "--- Capacity ---");
    list_littleFS_capacity();

    log_info(TAG, "");
    log_info(TAG, "--- Write ---");
    write_file_test();
    
    log_info(TAG, "--- Append ---");
    append_file_test();
    
    log_info(TAG, "--- Read byte by byte ---");
    read_file_test_bytes();
    log_info(TAG, "--- Read dynamic allocation ---");
    read_file_test_dynamic();
    log_info(TAG, "--- Read with buffer ---");
    read_file_test_buffer();
    
    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "--- Rename ---");
    rename_file_test();

    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    delete_test_files();
}

// ------------------------
// -- csv file
// ------------------------
void csv_file_experiment() {
    log_info(TAG, "--- CSV File ---");

    const char filename[] = "/climate.csv";
    File log = LittleFS.open(filename, "w", true);
    if (!log) {
        log_error(TAG, "Could not open %s in write mode", filename);
        return;
    }

    size_t count = 0;
    for (const auto& row : readings) {
        const int bytes_written = log.printf("%" PRId32 ",%.2f,%.2f\n", 
            row.timestamp,
            row.temperature,
            row.humidity
        );
        if (bytes_written < 0) {
            log_error(TAG, "Error writing to %s", filename);
            break;
        }
        ++count;
    }
    log.close();
    log_info(TAG, "Wrote %d records to %s", count, filename);
    
    log_info(TAG, "Reading %s", filename);
    log = LittleFS.open(filename, "r");
    if (!log) {
        log_error(TAG, "Could not open %s in read mode", filename);
        return;
    }
    count = 0;
    while (log.available()) {
        ClimateReading row {};
        String line = log.readStringUntil('\n');
        const int fields = std::sscanf(
            line.c_str(), 
            "%" SCNd32 ",%f,%f", 
            &row.timestamp, 
            &row.temperature, 
            &row.humidity
        );
        if (!fields == 3) {
            log_warning(TAG, "Invalid CSV records %s", line.c_str());
            continue;
        }

        ++count;
        log_info(TAG, "Timestamp: %u, temperature: %f, humidity %f",
            row.timestamp,
            row.temperature,
            row.humidity
        );
    }

    size_t file_size = log.size();
    log.close();

    log_info(TAG, "Read total of %d records from %s", count, filename);
    log_info(TAG, "Size %s: %u bytes", filename, file_size);
}

// ------------------------
// -- binary file
// ------------------------
static bool write_row(File& log, const ClimateReading& row) {
    const char* filename = CLIMATE_BIN;
    size_t bytes_written = log.write(
        reinterpret_cast<const uint8_t *>(&row), 
        sizeof(row)
    );
    if (bytes_written != sizeof(row)) {
        log_error(TAG, "Incomplete write to %s", filename);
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
            // break;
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
    // huh? can't call record_count(log)
    std::size_t file_size = log.size();
    std::size_t records = file_size / sizeof(ClimateReading);

    // std::size_t records = record_count(log);
    if (start_index > records) {
        log_error(TAG, "Start index %zu larger than record count %zu", start_index, records);
        return read_records;
    }

    // Position the file pointer
    const std::size_t offset = start_index * sizeof(ClimateReading);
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


// The file pointer is set before calling this function
static size_t display_rows(File& log) {
    size_t count = 0;
    while (log.available()) {
        ClimateReading row {};
        if (!read_row(log, row)) {
            return count;
        }

        ++count;
        log_info(TAG, "Timestamp: %u, temperature: %.2f, humidity %.2f",
            row.timestamp,
            row.temperature,
            row.humidity
        );
    }
    return count;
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

static std::size_t record_count(File& log) {
    std::size_t file_size = log.size();
    return file_size / sizeof(ClimateReading);
}

static void binary_file_experiment() {
    log_info(TAG, "--- Binary File ---");

    // Write some data
    const char* filename = CLIMATE_BIN;
    File log = LittleFS.open(filename, "w", true);
    if (!log) {
        log_error(TAG, "Could not open %s in write mode", filename);
        return;
    }

    size_t count = write_rows(log, readings);
    log.close();
    log_info(TAG, "Wrote %d records to %s", count, filename);

    // Read it back
    log_info(TAG, "Reading %s", filename);
    log = LittleFS.open(filename, "r");
    if (!log) {
        log_error(TAG, "Could not open %s in read mode", filename);
        return;
    }
    count = display_rows(log);
    if (count != record_count(log)) {
        log_warning(TAG, "Record counts disagree: local %zu record_count(): %zu",
            count, record_count(log));
    }

    size_t file_size = log.size();
    log.close();

    log_info(TAG, "Read total of %d records from %s", count, filename);
    log_info(TAG, "Size %s: %u bytes", filename, file_size);
}

static void binary_append_seek_experiment() {
    log_info(TAG, "--- Binary append and seek ---");

    // Write some data
    const char* filename = CLIMATE_BIN;
    File log = LittleFS.open(filename, "a");
    if (!log) {
        log_error(TAG, "Could not open %s in append mode", filename);
        return;
    }

    size_t count = write_rows(log, extra_readings);
    log.close();
    log_info(TAG, "Wrote another %zu records to %s", count, filename);

    // Read back just the last 2 records
    log_info(TAG, "Reading %s", filename);
    log = LittleFS.open(filename, "r");
    if (!log) {
        log_error(TAG, "Could not open %s in read mode", filename);
        return;
    }

    // How many records written?
    size_t file_size = log.size();
    size_t records = record_count(log);
    size_t remaining_bytes = file_size % sizeof(ClimateReading);
    log_info(TAG, "Size %s: %zu bytes, records: %zu, remaining bytes: %zu", 
        filename, 
        file_size, 
        records,
        remaining_bytes
    );

    if (remaining_bytes != 0) {
        log_info(TAG, "SHOULD DO SOMETHING ABOUT THIS, incomplete record");
        // ???
    }

    // Try to read back the last 2 records
    ClimateReading samples[10] {};
    std::size_t how_many = 2;
    count = read_samples(log, records - how_many, samples);
    log.close();
    display_samples(samples, how_many);

    log_info(TAG, "Read total of %zu extra records from %s", count, filename);
    log_info(TAG, "Size %s: %zu bytes", filename, file_size);
}

static void empty_file_experiment() {
    log_info(TAG, "--- Empty file ---");

    // Create an empty file
    const char* filename = "/empty.bin";
    File file = LittleFS.open(filename, "w", true);
    if (!file) {
        log_error(TAG, "Could not open %s in write mode", filename);
        return;
    }
    file.close();

    if (display_rows(file) == 0) {
        log_error(TAG, "Empty file %s", filename);
    }

    if (LittleFS.exists(filename)) {
        LittleFS.remove(filename);
    }
}

static void fewer_available_than_requested_experiment() {
    log_info(TAG, "--- Fewer requested than available ---");

    // Write a single record
    const char* filename = "/another_test.bin";
    File log = LittleFS.open(filename, "a", true);
    if (!log) {
        log_error(TAG, "Could not open %s in append mode", filename);
        return;
    }

    size_t count = write_rows(log, single_reading);
    log.close();
    log_info(TAG, "Wrote %zu record(s) to %s", count, filename);

    // Try to read back the last 2 records
    log = LittleFS.open(filename, "r");
    if (!log) {
        log_error(TAG, "Could not open %s in read mode", filename);
        return;
    }

    ClimateReading samples[10] {};
    std::size_t requested = 2;
    std::size_t available = record_count(log);
    std::size_t start_index = available > requested ? (available - requested) : 0;
    std::size_t how_many = std::min(requested, available);
    count = read_samples(log, start_index, samples, how_many);
    display_samples(samples, count);
    log_info(TAG, "Read total of %zu srecords from %s", count, filename);

    // and what if you set the start-index to be more than the number of recs?
    count = read_samples(log, 25, samples, how_many);
    display_samples(samples, count);
    log_info(TAG, "Start-index 25, read total of %zu srecords from %s", count, filename);

    log.close();

    if (LittleFS.exists(filename)) {
        LittleFS.remove(filename);
    }
}

static void create_persistence_file() {
    log_info(TAG, "--- Create persisted file ---");

    // Write some data
    const char* filename = CLIMATE_BIN;
    File log {};
    if (!open_file(log, filename, "w", true)) {
        return;
    }

    std::size_t count = write_rows(log, readings);
    count += write_rows(log, extra_readings);
    count += write_rows(log, single_reading);
    log.close();
    log_info(TAG, "Wrote %d records to %s", count, filename);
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
    size_t file_size = log.size();
    log.close();
    display_samples(samples, count);

    log_info(TAG, "Read total of %zu records from %s", count, filename);
    log_info(TAG, "Size %s: %zu bytes", filename, file_size);
}

static void write_incomplete_record() {
    log_info(TAG, "--- Writing incomplete record ---");

    // Write some data
    const char* filename = CLIMATE_BIN;
    File log {};
    if (!open_file(log, filename, "w", true)) {
        return;
    }

    size_t count = write_rows(log, readings);
    const uint8_t somejunk[] = "somejunk";
    size_t bytes_written = log.write(
        reinterpret_cast<const uint8_t *>(&somejunk), 
        sizeof(somejunk)
    );
    log.close();
    log_info(TAG, "Wrote %zu records and %zu bytes to %s ", count, bytes_written, filename);
}

static void incomplete_record_experiment() {
    write_incomplete_record();

    const char* filename = CLIMATE_BIN;    
    bool aligned = is_aligned(filename);
    log_info(TAG, "The file %s is aligned: %s ", filename, true_false(aligned));
    // file.close();
    
    if (!aligned) {
        log_info(TAG, "Repairing %s %zu bytes", filename, file_size());
        if (!repair_file(filename)) {
            log_error(TAG, "Error repairing %s", filename);
        } else {
            aligned = is_aligned(filename);
            log_info(TAG, "The file %s is aligned: %s %zu bytes", filename, true_false(aligned), file_size());
        }
    }    
    
    // Append more records
    File log {};
    if (!open_file(log, filename, "a")) {
        return;
    }

    write_rows(log, extra_readings);
    log.close();
    
    // Reopen and read all the records
    if (!open_file(log, filename, "r")) {
        return;
    }
    ClimateReading samples[10] {};
    size_t count = read_samples(log, 0, samples);
    log.close();

    display_samples(samples, count);

    log_info(TAG, "Size %s: records: %zu bytes: %zu", filename, count, file_size());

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

    // fundamental_experiments();
    // csv_file_experiment();
    // binary_file_experiment();
    // binary_append_seek_experiment();
    // empty_file_experiment();
    // fewer_available_than_requested_experiment();

    // create_persistence_file();
    // read_persisted_file();

    incomplete_record_experiment();

    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}