// filesystem_utils.h
#pragma once

#include <cstdint>
#include <vector>
// #include "LittleFS.h"
// #include "logging/logger.h"

// static constexpr char TAG[] = "StorageUtils";    // Logging

struct FileSystemInfo {
    const char* filesystem;
    uint32_t total_bytes;
    uint32_t used_bytes;
    uint32_t free_bytes;
};

enum class FileType {
    Regular,
    Directory,
    Other
};

struct FileInfo {
    std::string name;
    uint32_t size;  
    FileType type;  
};

// assumes a mounted filesystem
void file_system_info(FileSystemInfo& info);
// bool list_dir(const char* dir_name);
bool list_dir(const char* dir_name, std::vector<FileInfo>& files);
