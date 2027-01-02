// filesystem_utils.h

#include <cstdint>
// #include "LittleFS.h"
// #include "logging/logger.h"

// static constexpr char TAG[] = "StorageUtils";    // Logging

struct FileSystemInfo {
    const char* filesystem;
    uint32_t total_bytes;
    uint32_t used_bytes;
    uint32_t free_bytes;
};

// assumes a mounted filesystem
void file_system_info(FileSystemInfo& info);
bool list_dir(const char* dir_name);
