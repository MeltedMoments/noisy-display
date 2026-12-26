#include <Arduino.h>
#include "LittleFS.h"
#include "utilities/heartbeat.h"
#include "services/littlefs_service.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "LittleFSTest";    // Logging

static const char filename[] = "/test.txt";

static void write_file_test() {
  // create file if not found
    File file = LittleFS.open(filename, "w", true);
    if (!file){
        log_error(TAG, "Failed to open/create file %s", filename);
        return;
    }
    
    file.println("Hello Jennie");
    file.close();
}


static void append_file_test() {
    // open for append, don't create if not found (error)
    File file = LittleFS.open(filename, "a", false);
    if (!file) {
        log_error(TAG, "Failed to open file %s", filename);
        return;
    }
    
    file.println("Second line from me");
    file.println("This is the third line and a very nice line it is too");
    file.println("This is the fourth line and a very nice line it is too. This is the fourth line and a very nice line it is too. This is the fourth line and a very nice line it is too. ");
    file.println("5th line from me");
    file.close();
}


static void read_file_test_bytes() {
    File file = LittleFS.open(filename, "r");
    if (!file) {
        log_error(TAG, "Failed to open file %s", filename);
        return;
    }
    
    log_info(TAG, "File %s contents:", filename);
    while (file.available()){
        Serial.write(file.read());
    }
    file.close();
}


static void read_file_test_dynamic() {
    File file = LittleFS.open(filename, "r");
    if (!file) {
        log_error(TAG, "Failed to open file %s", filename);
        return;
    }
    
    log_info(TAG, "File %s contents:", filename);
    while (file.available()) {
      String line = file.readStringUntil('\n');
      Serial.println(line);
    }
    file.close();
}


static void read_file_test_buffer() {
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
    read_file_test_bytes();
    
    log_info(TAG, "");
    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
void loop() {
    heartbeat();
}