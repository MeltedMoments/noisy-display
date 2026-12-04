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



    Serial.println("Hello, mounting file system");
    if(! LittleFS.begin(false)){
      Serial.println("An Error has occurred while mounting LittleFS");
      return;
    }

    File file = LittleFS.open("/test.txt");
    if(!file){
      Serial.println("Failed to open file for reading");
      return;
    }

    Serial.println("File Content:");
    while(file.available()){
        Serial.write(file.read());
    }
    Serial.println();
    file.close();
