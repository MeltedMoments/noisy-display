// record_store.h
#pragma once

#include <cerrno>
#include <string>
#include <cstring>
#include <cstddef>
#include <cstdint>
#include <cinttypes>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <type_traits>

#include "record_file_header.h"
#include "logging/logger.h"  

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

    static constexpr std::size_t header_size() {return sizeof(RecordFileHeader);}
    static constexpr std::size_t record_size() {return sizeof(T);}
    const char* path() const {return _path.c_str();}
    uint32_t record_type() const {return _record_type;}
    uint16_t record_version() const {return _record_version;}

    bool exists() const;
    bool create();
    bool remove();

    bool read_header(RecordFileHeader& header) const;
    std::size_t file_size() const;
    std::size_t record_count() const;
    bool is_aligned() const;
    bool is_header_valid() const;

    bool append(const T& record);
    bool append(const T* records, std::size_t count);

    ssize_t read(std::size_t start_index, T* records, std::size_t count) const;
private:
    static constexpr char TAG[] = "RecordStore";    // Logging
    std::string _path;
    uint32_t _record_type;
    uint16_t _record_version;

    bool close_file(int fd) const;
    bool open_existing_file(int& fd, int oflag) const;
    bool write_header(int fd) const;
    bool read_header(int fd, RecordFileHeader& header) const;
    bool is_header_valid(const RecordFileHeader& header) const;
    bool is_valid_file(const T* records, std::size_t count, bool check_alignment = false) const;
};

// --------------------------------------------------
// CRUD functions
// --------------------------------------------------

template <typename T>
bool RecordStore<T>::exists() const {
    struct stat info {};   
    const int result = ::stat(_path.c_str(), &info);
    return result == 0 && S_ISREG(info.st_mode); 
}

template <typename T>
bool RecordStore<T>::close_file(int fd) const {
    const bool closed = ::close(fd) == 0;
    if (!closed) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Error closing '%s'",
             _path.c_str()
        );
    }
    return closed;
}

template <typename T>
bool RecordStore<T>::open_existing_file(int& fd, int oflag) const {
    int desc = ::open(_path.c_str(), oflag);
    if (desc < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Cannot open '%s'",
             _path.c_str()
        );
        return false;
    }
    fd = desc;
    return true;
}

template <typename T>
bool RecordStore<T>::create() {
    // Attempt to open in create mode, fail if it exists
    int fd = ::open(
        _path.c_str(),
        O_WRONLY | O_CREAT | O_EXCL, 
        S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH   //0644
    );
    if (fd < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Cannot create '%s'",
             _path.c_str()
        );
        return false;
    }

    // all okay so far, write the header (it deals with its own errors)
    const bool written = write_header(fd);
    const bool closed = close_file(fd);

    if (!written || !closed) {
        remove();
        return false;
    }

    return true;
}

template <typename T>
bool RecordStore<T>::remove() {
    const int result = ::unlink(_path.c_str());
    if (result < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Error deleting '%s'",
             _path.c_str()
        );
        return false;
    }
    return true;
}

// --------------------------------------------------
// RecordStore header
// --------------------------------------------------

// caller must pass a newly opened file-descriptor, positioned at the beginning
template <typename T>
bool RecordStore<T>::write_header(int fd) const {
    RecordFileHeader header {};
    header.magic = MAGIC;
    header.header_version = RECORD_HEADER_VERSION;
    header.record_version = _record_version;
    header.record_type = _record_type;
    header.record_size = record_size();

    ssize_t bytes_written = ::write(
        fd,
        &header,
        sizeof(header)
    );

    if (bytes_written < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Error writing header to '%s'",
             _path.c_str()
        );
    }

    return bytes_written == static_cast<ssize_t>(sizeof(header));
}

// public function: opens file, reads header, closes file
template <typename T>
bool RecordStore<T>::read_header(RecordFileHeader& header) const {
    int fd {};
    if (!open_existing_file(fd, O_RDONLY)) {
        return false;
    }

    const bool read = read_header(fd, header);
    const bool closed = close_file(fd);

    return read && closed;
}

// private overload: read header from already-opened file descriptor
// caller must pass a newly opened file-descriptor, positioned at the beginning
template <typename T>
bool RecordStore<T>::read_header(int fd, RecordFileHeader& header) const {
    RecordFileHeader result {};
    ssize_t bytes_read = ::read(fd, &result, sizeof(result)); 
    if (bytes_read < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Cannot read '%s'",
             _path.c_str()
        );
        return false;     
    }

    if (bytes_read != sizeof(header)) {
        log_error(TAG, "Incomplete header record, bytes read %zd, should be %zu", 
            bytes_read, sizeof(header));
        return false;
    }

    header = result;
    return true;
}

template <typename T>
bool RecordStore<T>::is_header_valid() const {
    RecordFileHeader header {};
    if (read_header(header)) {
        return is_header_valid(header);
    }
    return false;
}

template <typename T>
bool RecordStore<T>::is_header_valid(const RecordFileHeader& header) const {
    if (header.magic != MAGIC) {
        log_error(TAG, "Invalid record file signature");
        return false;
    }

    if (header.header_version != RECORD_HEADER_VERSION) {
        log_error(TAG, "File header version incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            RECORD_HEADER_VERSION, header.header_version);
        return false;
    }

    if (header.record_version != _record_version) {
        log_error(TAG, "File record version incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            _record_version, header.record_version);
        return false;
    }

    if (header.record_type != _record_type) {
        log_error(TAG, "RecordType incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            _record_type, header.record_type);
        return false;
    }

    if (header.record_size != record_size()) {
        log_error(TAG, "Record size incompatible, expected %" PRIu32 
            ", actual %" PRIu32,
            record_size(), header.record_size);
        return false;
    }

    return true;
}

// --------------------------------------------------
// RecordStore characteristics
// --------------------------------------------------

template <typename T>
std::size_t RecordStore<T>::file_size() const {
    struct stat info {};

    const int result = ::stat(_path.c_str(), &info);

    if (result < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Could not get file info '%s'",
             _path.c_str()
        );
        return 0;  
    }

    return S_ISREG(info.st_mode)
        ? static_cast<std::size_t>(info.st_size)
        : 0;
}

template <typename T>
bool RecordStore<T>::is_aligned() const {
    const std::size_t filesize = file_size();
    const std::size_t headersize = header_size();
    if (filesize < headersize) {
        return false;
    }
    return (filesize - headersize) % record_size() == 0;
}

template <typename T>
std::size_t RecordStore<T>::record_count() const {
    const std::size_t filesize = file_size();
    const std::size_t headersize = header_size();
    if (filesize < headersize) {
        return 0;
    }
    return (filesize - headersize) / record_size();
}

// --------------------------------------------------
// Append records
// --------------------------------------------------
/// JENNIE JENNIE As yet unused, but can be called by both append() and read()?
/// JENNIE JENNIE As yet unused, but can be called by both append() and read()?
/// JENNIE JENNIE As yet unused, but can be called by both append() and read()?
template <typename T>
bool RecordStore<T>::is_valid_file(const T* records, std::size_t count, bool check_alignment) const {
    // Has the file been created?
    if (! exists()) {
        return false;
    }

    // check for potential overflow
    if (count > static_cast<std::size_t>(
            std::numeric_limits<ssize_t>::max()
        ) / record_size()) {
        log_warning(TAG, "Unreasonable count %zu", count);
        return false;
    }

    // Does the recordstore have a valid header and aligned correctly?
    // this opens and closes so prob won't work in multi-thread
    if (! is_header_valid()) {
        log_warning(TAG, "The RecordStore %s header is invalid", _path.c_str());
        return false;
    }

    if (check_alignment && ! is_aligned()) {
        log_warning(TAG, "The RecordStore %s is unaligned", _path.c_str());
        return false;
    }

    // Check the parameters
    // passing a nullptr with count 0 is valid (and then there's nothing to do)
    if (count == 0) {
        return true;
    }
    if (records == nullptr) {
        return false;
    }

    return true;
}

template <typename T>
bool RecordStore<T>::append(const T& record) {
    return append(&record, 1);
}

template <typename T>
bool RecordStore<T>::append(const T* records, std::size_t count) {
    // Has the file been created?
    if (! exists()) {
        return false;
    }

    // check for potential overflow
    const std::size_t bytes_to_write = count * sizeof(T);
    if (count > static_cast<std::size_t>(
            std::numeric_limits<ssize_t>::max()
        ) / record_size()) {
        // if (count != 0 && bytes_to_write / count != sizeof(T)) {
        log_warning(TAG, "Unreasonable count %zu", count);
        return false;
    }

    // Does the recordstore have a valid header and aligned correctly?
    // this opens and closes so prob won't work in multi-thread
    if (! is_header_valid()) {
        log_warning(TAG, "The RecordStore %s header is invalid", _path.c_str());
        return false;
    }

    if (! is_aligned()) {
        log_warning(TAG, "The RecordStore %s is unaligned", _path.c_str());
        return false;
    }

    // Check the parameters
    // passing a nullptr with count 0 is valid (and then there's nothing to do)
    if (count == 0) {
        return true;
    }
    if (records == nullptr) {
        return false;
    }

    // Finally, write the records
    int fd {};
    if (!open_existing_file(fd, O_WRONLY | O_APPEND)) {
        return false;
    }
    ssize_t bytes_written = ::write(
        fd,
        records,
        bytes_to_write
    );

    // check whether the records were completely written
    bool written = false;
    if (bytes_written < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Error writing records to '%s'",
             _path.c_str()
        );
    } else if (bytes_written != bytes_to_write) {
        log_error(TAG, "Incomplete write, bytes written %zd, should be %zu",
            bytes_written, bytes_to_write
        );
    } else {
        written = true;
    }

    const bool closed = close_file(fd);

    return written && closed;
}

// --------------------------------------------------
// Read records
// --------------------------------------------------

template <typename T>
ssize_t RecordStore<T>::read(
    std::size_t start_index, 
    T* records, 
    std::size_t count
) const {
    // Has the file been created?
    if (! exists()) {
        log_error(TAG, "File does not exist for RecordStore %s", _path.c_str());
        return -1;
    }

    // check for potential overflow
    const std::size_t bytes_to_read = count * sizeof(T);
    if (count > static_cast<std::size_t>(
            std::numeric_limits<ssize_t>::max()
        ) / record_size()) {
        log_warning(TAG, "Unreasonable count %zu", count);
        return -1;
    }

    // Does the recordstore have a valid header?
    // this opens and closes so prob won't work in multi-thread
    if (! is_header_valid()) {
        log_warning(TAG, "The RecordStore %s header is invalid", _path.c_str());
        return -1;
    }

    // Check the parameters
    // passing a nullptr with count 0 is valid (and then there's nothing to do)
    if (count == 0) {
        return 0;
    }
    if (records == nullptr) {
        return -1;
    }

    // Check the start index against the number of available records
    const std::size_t rec_count = record_count();
    if (start_index >= rec_count) {
        log_warning(TAG, "Start index greater than the number of records %zu", records);
        return start_index == rec_count ? 0 : -1;
    }

    // Clamp the count, calculate the offset
    std::size_t available = std::min(rec_count - start_index, count);
    off_t offset = header_size() + start_index * record_size();

    // Finally, attempt to read the records
    int fd {};
    if (!open_existing_file(fd, O_RDONLY)) {
        return -1;
    }

    // seek
    off_t pos = ::lseek(fd, offset, SEEK_SET);
    if (pos < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Error seeking '%s' offset %zd",
             _path.c_str(),
             offset
        );
        return -1;
    }

    if (pos != offset) {
        log_error(TAG, 
            "Error seeking '%s' offset %zd",
             _path.c_str(),
             offset
        );
        return -1;
    }

    // read
    ssize_t bytes_read = ::read(fd, records, bytes_to_read); 
    if (bytes_read < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Cannot read '%s'",
             _path.c_str()
        );
        return -1;     
    }

    if (bytes_read != bytes_to_read) {
        // WRONG MESSAGE
        // WRONG MESSAGE
        // WRONG MESSAGE
        log_error(TAG, "Incomplete read, bytes read %zd, should be %zu", 
            bytes_read, bytes_to_read);
        return -1;
    }

    // more validation required

    return bytes_read / record_size();
}
