// record_store.h
#pragma once

#include <string>
#include <cstddef>
#include <fcntl.h>
// // #include "utilities/logger_esp32.h"

// static constexpr char TAG[] = "RecordStore";    // Logging

template <typename T>
class RecordStore {
public:
    static_assert(std::is_trivially_copyable_v<T>);
    
    explicit RecordStore(
        const char* path,
        uint32_t record_type,
        uint16_t record_version
    ) : _path {path},
        _record_type {record_type},
        _record_version {record_version}
    {}

    static constexpr std::size_t record_size() {return sizeof(T);}
    const char* path() const {return _path.c_str();}
    uint32_t record_type() const {return _record_type;}
    uint16_t record_version() const {return _record_version;}

    bool exists() const;
    bool create();
    bool remove();

private:
    std::string _path;
    uint32_t _record_type;
    uint16_t _record_version;
};

template <typename T>
bool RecordStore<T>::exists() const {
    struct stat info {};   
    const int result = ::stat(_path.c_str(), &info);
    return result == 0 && S_ISREG(info.st_mode); 
}

template <typename T>
bool RecordStore<T>::create() {
    int fd = ::open(
        _path.c_str(),
        O_WRONLY | O_CREAT | O_EXCL, 
        S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH   //0644
    );
    if (fd < 0) {
        // error creating
        return false;
    }
    if (::close(fd) < 0) {
        // error closing
        return false;
    }
    return true;
}


template <typename T>
bool RecordStore<T>::remove() {
    if (! exists()) {
        return false;
    }
    if (::unlink(_path.c_str()) < 0) {
        return false;
    }
    return true;
}
// int file_desc; 
// file_desc = ::open(_path.c_str(), O_RDONLY | O_CREAT | O_EXCL);
// return file_desc != -1;

// inline bool exists_test3 (const std::string& name) {
//   struct stat buffer;   
//   return (stat (name.c_str(), &buffer) == 0); 
// }
