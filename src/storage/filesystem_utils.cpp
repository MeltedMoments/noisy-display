// filesystem_utils.cpp

#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include "LittleFS.h"
#include "logging/logger.h"
#include "filesystem_utils.h"

static constexpr char TAG[] = "StorageUtils";    // Logging

// assumes a mounted filesystem
void file_system_info(FileSystemInfo& info) {
    info.filesystem = "LittleFS";
    info.total_bytes = LittleFS.totalBytes();
    info.used_bytes = LittleFS.usedBytes();
    info.free_bytes = info.total_bytes - info.used_bytes;
}

static DIR* open_dir(const char* dir_name){
    DIR* dir_ptr = ::opendir(dir_name);
    if (dir_ptr == nullptr) {
        log_error(TAG, "Could not open directory %s", dir_name);
    }
    return dir_ptr;
}

static bool close_dir(DIR* dir_ptr, const char* dir_name) {
    if (dir_ptr == nullptr) {
        return false;
    }
    
    const int result = ::closedir(dir_ptr);
    if (result < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error,
             "Error opening directory '%s'", dir_name);
        return false;
    }
    return true;
}

static bool dir_entry(DIR* dir_ptr, dirent*& entry, const char* dir_name) {
    errno = 0;
    entry = ::readdir(dir_ptr);
    const int error = errno;
    if (entry != nullptr) {
        return true;
    }
    
    // entry is nullptr, if error zero then we reached the end of the list
    if (error == 0) {
        return true;
    } 

    // There was an error
    log_error_with_errno(TAG, error,
            "Error reading directory '%s'", dir_name);
    return false;
}

static bool file_info(const char* dir_name, dirent*& entry, FileInfo& file_info) {
    struct stat info {};

    std::string path = dir_name;
    path += "/";
    path += entry->d_name;

    const int result = ::stat(path.c_str(), &info);
    if (result < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error,
             "Error opening directory '%s'", path.c_str());
        return false;
    }

    file_info.name = entry->d_name;
    file_info.size = 0;
    if  (S_ISREG(info.st_mode)) {
        file_info.size = static_cast<uint32_t>(info.st_size);
        file_info.type = FileType::Regular;
    } else if (S_ISDIR(info.st_mode)) {
        file_info.type = FileType::Directory;
    } else {
        file_info.type = FileType::Other;
    }
    return true;
}

bool list_dir(const char* dir_name, std::vector<FileInfo>& files) {
    DIR* dir_ptr = open_dir(dir_name);
    if (dir_ptr == nullptr) {
        return false;
    }

    dirent* entry = nullptr;
    bool result = dir_entry(dir_ptr, entry, dir_name);
    while (result) {
        if (entry == nullptr) {
            break;
        }
        FileInfo info {};
        if (!file_info(dir_name, entry, info)) {
            break;
        }
        files.push_back(info);
        result = dir_entry(dir_ptr, entry, dir_name);
    }

    return close_dir(dir_ptr, dir_name);
}
