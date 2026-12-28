#include <Arduino.h>
#include <cstdio>
#include <cinttypes>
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

static void write_file_test() {
  // create file if not found
    File file = LittleFS.open(FILENAME, "w", true);
    if (!file){
        log_error(TAG, "Failed to open/create file %s", FILENAME);
        return;
    }
    
    file.println("Hello Jennie");
    file.close();
}


static void append_file_test() {
    // open for append, don't create if not found (error)
    File file = LittleFS.open(FILENAME, "a", false);
    if (!file) {
        log_error(TAG, "Failed to open file %s", FILENAME);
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
static bool write_row(File log, const ClimateReading& row) {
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
// static size_t write_rows(File log, const ClimateReading[] readings) {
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

static bool read_row(File log, ClimateReading& row) {
    const char* filename = CLIMATE_BIN;
    size_t bytes_read = log.read(
        reinterpret_cast<uint8_t *>(&row), 
        sizeof(row)
    );
    if (bytes_read != sizeof(row)) {
        log_error(TAG, "Incomplete record in %s", filename);
        return false;
    }
    return true;
}

// The file pointer is set before calling this function
static size_t display_rows(File log) {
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

void binary_file_experiment() {
    log_info(TAG, "--- Binary File ---");

    // Write some data
    const char* filename = CLIMATE_BIN;
    File log = LittleFS.open(filename, "w", true);
    if (!log) {
        log_error(TAG, "Could not open %s in write mode", filename);
        return;
    }

    size_t count = write_rows(log, readings);
    // size_t count = 0;
    // for (const auto& row : readings) {
    //     if (!write_row(log, row)) {
    //         break;
    //     }
    //     ++count;
    // }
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
    // count = 0;
    // while (log.available()) {
    //     ClimateReading row {};
    //     if (!read_row(log, row)) {
    //         break;
    //     }
    //     ++count;
    //     log_info(TAG, "Timestamp: %u, temperature: %.2f, humidity %.2f",
    //         row.timestamp,
    //         row.temperature,
    //         row.humidity
    //     );
    // }

    size_t file_size = log.size();
    log.close();

    log_info(TAG, "Read total of %d records from %s", count, filename);
    log_info(TAG, "Size %s: %u bytes", filename, file_size);
}

void binary_append_seek_experiment() {
    log_info(TAG, "--- Binary append and seek ---");

    // Write some data
    const char* filename = CLIMATE_BIN;
    File log = LittleFS.open(filename, "a");
    if (!log) {
        log_error(TAG, "Could not open %s in append mode", filename);
        return;
    }

    size_t count = write_rows(log, extra_readings);
    // size_t count = 0;
    // for (const auto& row : extra_readings) {
    //     if (!write_row(log, row)) {
    //         break;
    //     }
    //     ++count;
    // }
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
    size_t records = file_size / sizeof(ClimateReading);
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
    const size_t requested_records = 2;
    const size_t returned_records = std::min(records, requested_records);
    const size_t offset = 
        (records - returned_records) * sizeof(ClimateReading);
    if (!log.seek(offset)) {
        log_error(TAG, "Seek failed %s", filename);
        return;
    }
    // log.seek((records - 2) * sizeof(ClimateReading));

    // count = 0;
    // while (log.available()) {
    //     ClimateReading row {};
    //     if (!read_row(log, row)) {
    //         break;
    //     }

    //     ++count;
    //     log_info(TAG, "Timestamp: %u, temperature: %.2f, humidity %.2f",
    //         row.timestamp,
    //         row.temperature,
    //         row.humidity
    //     );
    // }
    
    count = display_rows(log);
    log.close();

    log_info(TAG, "Read total of %zu extra records from %s", count, filename);
    log_info(TAG, "Size %s: %zu bytes", filename, file_size);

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
    csv_file_experiment();
    binary_file_experiment();
    binary_append_seek_experiment();

    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}