// littlefs_service.cpp

#include "LittleFS.h"
#include "littlefs_service.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "LittleFSServices";    // Logging


void list_files(const char* dir_name, unsigned depth) {
    File dir = LittleFS.open(dir_name);

    if (!dir || !dir.isDirectory()) {
        log_error(TAG, "Failed to open directory");
        return;
    }

    File entry = dir.openNextFile();
    const int indent = static_cast<int>(depth * 4);

    while (entry) {
        if (entry.isDirectory()) {
            Serial.printf(
                "%*s%s/\n",
                indent, "", entry.name()
            );
            log_debug(TAG, "entry path: %s name %s", entry.path(), entry.name());
            list_files(entry.path(), depth + 1);
        } else {
            Serial.printf(
                "%*s%-28s: %8u bytes\r\n",
                indent, "",
                entry.name(),
                // "%*s%*s: %8u bytes\r\n",
                // indent, "",
                // 28 - indent, "",
                // entry.name(),
                static_cast<unsigned>(entry.size())
            );
        }

        entry = dir.openNextFile();
    }
}

void list_littleFS_capacity() {    
    Serial.printf("LittleFS total: %u bytes\r\n",
        static_cast<unsigned>(LittleFS.totalBytes()));

    Serial.printf("LittleFS used: %u bytes\r\n",
        static_cast<unsigned>(LittleFS.usedBytes()));
}
