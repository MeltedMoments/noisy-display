// filesystem_utils_test.cpp

#include <Arduino.h>
#include <vector>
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

    // list_dir("/littlefs/");
    std::vector<FileInfo> files {};
    if (list_dir("/littlefs", files)) {
        log_debug(TAG, "There are %zu entries", files.size());
        for (const auto file : files) {
            log_debug(TAG, "Name: %s size: %zu type: %d",  
                file.name.c_str(), file.size, file.type);
        }
    }
    // log_info(TAG, "");
    // log_info(TAG, "--- Directory listing ---");
    // list_files();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();

}
 
void loop() {
    heartbeat();
}