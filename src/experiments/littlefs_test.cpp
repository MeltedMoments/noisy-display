#include <Arduino.h>
#include "LittleFS.h"
#include "utilities/heartbeat.h"
#include "services/littlefs_service.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "LittleFSTest";    // Logging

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
    
    // File file = LittleFS.open("/test.txt");
    // if (!file){
    //   log_error(TAG, "Failed to open file for reading");
    //   return;
    // }
    
    // log_debug(TAG, "File Content:");
    // while(file.available()){
    //     Serial.write(file.read());
    // }
    // Serial.println();
    // file.close();

    log_info(TAG, "--- Directory listing ---");
    list_files();

    log_info(TAG, "--- Capacity ---");
    list_littleFS_capacity();

    log_info(TAG, "Goodbye, unmounting file system");
    LittleFS.end();
}
 
// void heartbeat() {
//     if (update_heartbeat()) {
//         Serial.println("Heartbeat");
//     }
// }

void loop() {
    heartbeat();
}