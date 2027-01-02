// filesystem_utils.cpp

#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include "LittleFS.h"
// #include "littlefs_service.h"
#include "logging/logger.h"
#include "filesystem_utils.h"

static constexpr char TAG[] = "StorageUtils";    // Logging

// enum class FileType {
//     Regular,
//     Directory,
//     Other
// };

// struct FileSystemInfo {
//     const char* filesystem;
//     uint32_t total_bytes;
//     uint32_t used_bytes;
//     uint32_t free_bytes;
// };

// struct FileInfo {
//     std::string name;
//     uint32_t size;  
//     FileType type;  
// };

// struct  DirectoryInfo {
//     const char* name;
//     FileInfo* files;
//     uint32_t file_count;
// };

// assumes a mounted filesystem
void file_system_info(FileSystemInfo& info) {
    info.filesystem = "LittleFS";
    info.total_bytes = LittleFS.totalBytes();
    info.used_bytes = LittleFS.usedBytes();
    info.free_bytes = info.total_bytes - info.used_bytes;
}

static bool close_dir(DIR* dir_ptr, const char* dir_name) {
    int result = ::closedir(dir_ptr);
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

static bool file_info(const char* path, FileInfo& file_info) {
// static std::size_t file_size(const char* path = "/littlefs/climate.bin") {
    // log_debug(TAG, "Info for %s", path);
    struct stat info {};

    int result = ::stat(path, &info);
    if (result < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error,
             "Error opening directory '%s'", path);
        return false;
    }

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
    DIR* dir_ptr = ::opendir(dir_name);
    if (dir_ptr == nullptr) {
        log_error(TAG, "Could not open directory %s", dir_name);
        return false;
    }

    dirent* entry = nullptr;
    bool result = dir_entry(dir_ptr, entry, dir_name);
    while (result) {
        if (entry == nullptr) {
            // log_debug(TAG, "End of dir %s", dir_name);
            break;
        }
        // log_debug(TAG, "entry: %s\n", static_cast<char*>(entry.d_name));
        // log_debug(TAG, "entry: %s\n", entry->d_name);
        FileInfo info {
            entry->d_name
        };
        std::string path = dir_name;
        path += "/";
        path += entry->d_name;
        if (!file_info(path.c_str(), info)) {
            break;
        }
        files.push_back(info);
        result = dir_entry(dir_ptr, entry, dir_name);
    }
    // log_debug(TAG, "Now there are %zu entries", files.size());
    return close_dir(dir_ptr, dir_name);
}


    // File dir = LittleFS.open(dir_name);

    // if (!dir || !dir.isDirectory()) {
    //     log_error(TAG, "Failed to open directory");
    //     return;
    // }

//     File entry = dir.openNextFile();
//     const int indent = static_cast<int>(depth * 4);

//     while (entry) {
//         if (entry.isDirectory()) {
//             Serial.printf(
//                 "%*s%s/\n",
//                 indent, "", entry.name()
//             );
//             log_debug(TAG, "entry path: %s name %s", entry.path(), entry.name());
//             list_files(entry.path(), depth + 1);
//         } else {
//             Serial.printf(
//                 "%*s%-28s: %8u bytes\r\n",
//                 indent, "",
//                 entry.name(),
//                 static_cast<unsigned>(entry.size())
//             );
//         }

//         entry = dir.openNextFile();
//     }
// }

// void list_littleFS_capacity() {    
//     Serial.printf("LittleFS total: %u bytes\r\n",
//         static_cast<unsigned>(LittleFS.totalBytes()));

//     Serial.printf("LittleFS used: %u bytes\r\n",
//         static_cast<unsigned>(LittleFS.usedBytes()));
// }
