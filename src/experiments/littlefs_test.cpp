#include <Arduino.h>
#include <cstdio>
#include "LittleFS.h"
#include "utilities/heartbeat.h"
#include "services/littlefs_service.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "LittleFSTest";    // Logging

static const char FILENAME[] = "/test.txt";
static const char NEW_FILENAME[] = "/was_test.txt";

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


// -- csv file
struct ClimateReading {
    uint32_t timestamp;
    float temperature;
    float humidity;
};

ClimateReading readings[] = {
    {1797496466, 19.48, 57.63},
    {1797496481, 19.49, 56.98},
    {1797496496, 19.49, 57.35},
};


void csv_file_experiments() {
    log_info(TAG, "--- CSV File ---");

    const char filename[] = "/climate.csv";
    File log = LittleFS.open(filename, "w", true);
    for (const auto& row : readings) {
        log.printf("%lu,%.2f,%.2f\n", 
            row.timestamp,
            row.temperature,
            row.humidity
        );
    }
    log.close();

    log = LittleFS.open(filename, "r");
    ClimateReading row {};
    while (log.available()) {
        String line = log.readStringUntil('\n');
        // const char* str = line.c_str();
        std::sscanf(line.c_str(), "%u,%f,%f", &row.timestamp, &row.temperature, &row.humidity);
        log_info(TAG, "Timestamp: %u, temperature: %f, humidity %f",
            row.timestamp,
            row.temperature,
            row.humidity
        );
    }

    log.close();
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

    csv_file_experiments();


    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}