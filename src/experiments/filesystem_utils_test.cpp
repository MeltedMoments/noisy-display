// filesystem_utils_test.cpp

#include <Arduino.h>
#include <LittleFS.h>
#include "utilities/heartbeat.h"
#include "logging/logger.h"
#include "storage/filesystem_utils.h"

static constexpr char TAG[] = "StorageUtilsTest";    // Logging

void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    setup_logging(LogLevel::DEBUG);
    set_log_level("Heartbeat", LogLevel::NONE);
    delay(5000);

    log_info(TAG, "Hello, mounting file system");
    if (!LittleFS.begin(false)){
        log_error(TAG, "An Error has occurred while mounting LittleFS");
        return;
    }

    FileSystemInfo info {};
    file_system_info(info);
    log_debug(TAG, "FS: %s", info.filesystem);
    log_debug(TAG, "Total bytes: %zu", info.total_bytes);
    log_debug(TAG, "Used bytes:  %zu", info.used_bytes);
    log_debug(TAG, "Free bytes:  %zu", info.free_bytes);

    list_dir("/littlefs/");
    list_dir("/littlefs/js");
    // log_info(TAG, "");
    // log_info(TAG, "--- Directory listing ---");
    // list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();

}
 
void loop() {
    heartbeat();
}