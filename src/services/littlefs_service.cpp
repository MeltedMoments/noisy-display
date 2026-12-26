// littlefs_service.cpp

#include "LittleFS.h"
#include "littlefs_service.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "LittleFSServices";    // Logging

// void list_files() {
//     File root = LittleFS.open("/");

//     if (!root || !root.isDirectory()) {
//         log_error(TAG, "Failed to open root directory");
//         return;
//     }

//     File file = root.openNextFile();

//     while (file) {
//         Serial.printf(
//             "%s: %s %u bytes\r\n",
//             file.isDirectory() ? "DIR " : "FILE",
//             file.name(),
//             static_cast<unsigned>(file.size())
//         );

//         file = root.openNextFile();
//     }
// }

void list_files(const char* dir_name) {
    File dir = LittleFS.open(dir_name);
    // File root = LittleFS.open("/");

    if (!dir || !dir.isDirectory()) {
        log_error(TAG, "Failed to open directory");
        return;
    }

    File entry = dir.openNextFile();

    while (entry) {
        if (entry.isDirectory()) {
            Serial.printf(
                "DIR: %s\r\n",
                entry.name()
            );
            log_debug(TAG, "entry path: %s name %s", entry.path(), entry.name());
            list_files(entry.path());
        } else {
            Serial.printf(
                "%s: %u bytes\r\n",
                entry.name(),
                static_cast<unsigned>(entry.size())
            );
        }
        
        entry = dir.openNextFile();
    }
}

// LittleFS.mkdir("/logs");

// File dir = LittleFS.open("/");
// File entry = dir.openNextFile();
// while (entry) {
//   Serial.printf("%s %s %u\n", entry.isDirectory() ? "DIR " : "FILE",
//                 entry.name(), entry.size());
//   entry = dir.openNextFile();
// }

void list_littleFS_capacity() {    
    Serial.printf("LittleFS total: %u bytes\r\n",
        static_cast<unsigned>(LittleFS.totalBytes()));

    Serial.printf("LittleFS used: %u bytes\r\n",
        static_cast<unsigned>(LittleFS.usedBytes()));
}



    // Serial.println("Hello, mounting file system");
    // if(! LittleFS.begin(false)){
    //   Serial.println("An Error has occurred while mounting LittleFS");
    //   return;
    // }

    // File file = LittleFS.open("/test.txt");
    // if(!file){
    //   Serial.println("Failed to open file for reading");
    //   return;
    // }

    // Serial.println("File Content:");
    // while(file.available()){
    //     Serial.write(file.read());
    // }
    // Serial.println();
    // file.close();
