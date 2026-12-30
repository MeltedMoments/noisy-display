// record_store.h
#pragma once

#include <string>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "utilities/logger.h"   // how to log??
#include "record_file_header.h"
#include "utilities/logger.h"

static constexpr char TAG[] = "RecordStore";    // Logging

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

    bool write_header(int fd) const;
    bool close_file(int fd) const;
};

template <typename T>
bool RecordStore<T>::exists() const {
    struct stat info {};   
    const int result = ::stat(_path.c_str(), &info);
    return result == 0 && S_ISREG(info.st_mode); 
}

template <typename T>
bool close_file(int fd) {
    return ::close(fd) >=0;
}

template <typename T>
bool RecordStore<T>::create() {
    log_info(TAG, "Hello from create()");
    int fd = ::open(
        _path.c_str(),
        O_WRONLY | O_CREAT | O_EXCL, 
        S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH   //0644
    );
    if (fd < 0) {
        return false;
    }

    // all okay so far, write the header
    const bool written = write_header(fd);
    const bool closed = ::close(fd) == 0;

    if (!written || !closed) {
        // log it
        ::unlink(_path.c_str());
        return false;
    }

    return true;
}

template <typename T>
bool RecordStore<T>::remove() {
    return ::unlink(_path.c_str()) == 0;
}

// caller must pass a newly opened file-descriptor, positioned at the beginning
template <typename T>
bool RecordStore<T>::write_header(int fd) const {
    RecordFileHeader header {};
    //     MAGIC,
    //     RECORD_HEADER_VERSION,
    //     _record_version,
    //     _record_type,
    //     _record_size
    // };
    header.magic = MAGIC;
    header.header_version = RECORD_HEADER_VERSION;
    header.record_version = _record_version;
    header.record_type = _record_type;
    header.record_size = record_size();
    // off_t pos = lseek(fd, 0, SEEK_CUR);
    // if (pos != 0) {
    //     // log_error(TAG, "Write header seek failed ");
    //     return false;
    // }

    ssize_t bytes_written = ::write(
        fd,
        &header,
        // reinterpret_cast<const uint8_t *>(&header), 
        sizeof(header)
    );

    return bytes_written == static_cast<ssize_t>(sizeof(header));
}
