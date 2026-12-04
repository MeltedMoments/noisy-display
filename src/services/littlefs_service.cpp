// littlefs_service.cpp

#include "LittleFS.h"

void list_files() {
    File root = LittleFS.open("/");

    if (!root || !root.isDirectory()) {
        Serial.println("Failed to open root directory");
        return;
    }

    File file = root.openNextFile();

    while (file) {
        Serial.printf(
            "%s: %u bytes\r\n",
            file.name(),
            static_cast<unsigned>(file.size())
        );

        file = root.openNextFile();
    }
}

void list_littleFS_capacity() {    
    Serial.printf("LittleFS total: %u bytes\r\n",
        static_cast<unsigned>(LittleFS.totalBytes()));

    Serial.printf("LittleFS used: %u bytes\r\n",
        static_cast<unsigned>(LittleFS.usedBytes()));
}
