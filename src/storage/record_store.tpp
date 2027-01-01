// record_store.tpp

#include <cerrno>
#include <string>
#include <cstring>
#include <algorithm>
#include <limits>
#include <cstddef>
#include <cstdint>
#include <cinttypes>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <type_traits>

#include "record_file_header.h"
#include "file_descriptor.h"
#include "logging/logger.h"  

// --------------------------------------------------
// CRUD functions
// --------------------------------------------------

template <typename T>
bool RecordStore<T>::exists() const {
    std::lock_guard<std::mutex> lock{_mutex};
    return exists_unlocked();
}

template <typename T>
bool RecordStore<T>::exists_unlocked() const {
    struct stat info {};   
    const int result = ::stat(_path.c_str(), &info);
    return result == 0 && S_ISREG(info.st_mode); 
}

template <typename T>
FileDescriptor RecordStore<T>::open_existing_file(int oflag) const {
    const int fd = ::open(_path.c_str(), oflag);

    if (fd < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Cannot open '%s'",
             _path.c_str()
        );
    }
    return FileDescriptor(fd);
}

template <typename T>
bool RecordStore<T>::create() {
    std::lock_guard<std::mutex> lock{_mutex};
    return create_unlocked();
}


template <typename T>
bool RecordStore<T>::create_unlocked() {
    // Attempt to open in create mode, fail if it exists
    FileDescriptor file{
        open(
            _path.c_str(),
            O_WRONLY | O_CREAT | O_EXCL, 
            S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH   //0644
        )
    };
    if (!file.is_valid()) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Cannot create '%s'",
             _path.c_str()
        );
        return false;
    }

    // all okay so far, write the header (it deals with its own errors)
    const bool written = write_header(file.get());
    const bool closed = file.close();

    if (!written || !closed) {
        remove_unlocked();
        return false;
    }

    return true;
}

template <typename T>
bool RecordStore<T>::remove() {
    std::lock_guard<std::mutex> lock{_mutex};
    return remove_unlocked();
}

template <typename T>
bool RecordStore<T>::remove_unlocked() {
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
    std::lock_guard<std::mutex> lock{_mutex};
    return read_header_unlocked(header);
}


template <typename T>
bool RecordStore<T>::read_header_unlocked(RecordFileHeader& header) const {
    auto file = open_existing_file(O_RDONLY);

    if (!file.is_valid()) {
        return false;
    }
 
    const bool read = read_header(file.get(), header);
    const bool closed = file.close();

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
    std::lock_guard<std::mutex> lock{_mutex};
    return is_header_valid_unlocked();
}

template <typename T>
bool RecordStore<T>::is_header_valid_unlocked() const {
    RecordFileHeader header {};
    if (read_header_unlocked(header)) {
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
    std::lock_guard<std::mutex> lock{_mutex};
    return file_size_unlocked();
}

template <typename T>
std::size_t RecordStore<T>::file_size_unlocked() const {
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
    std::lock_guard<std::mutex> lock{_mutex};
    return is_aligned_unlocked();
}

template <typename T>
bool RecordStore<T>::is_aligned_unlocked() const {
    const std::size_t filesize = file_size_unlocked();
    const std::size_t headersize = header_size();
    if (filesize < headersize) {
        return false;
    }
    return (filesize - headersize) % record_size() == 0;
}

template <typename T>
std::size_t RecordStore<T>::record_count() const {
    std::lock_guard<std::mutex> lock{_mutex};
    return record_count_unlocked();
}

template <typename T>
std::size_t RecordStore<T>::record_count_unlocked() const {
    const std::size_t filesize = file_size_unlocked();
    const std::size_t headersize = header_size();
    if (filesize < headersize) {
        return 0;
    }
    return (filesize - headersize) / record_size();
}

// caller mut hold _mutex
template <typename T>
bool RecordStore<T>::validate_request(
    const T* records, 
    std::size_t count, 
    bool check_alignment
) const {
    // Has the file been created?
    if (! exists_unlocked()) {
        return false;
    }

    // check for potential overflow
    if (count > static_cast<std::size_t>(
            std::numeric_limits<ssize_t>::max()
        ) / record_size()) {
        log_warning(TAG, "Unreasonable count %zu", count);
        return false;
    }

    // Does the recordstore have a valid header
    // this opens and closes so prob won't work in multi-thread
    if (! is_header_valid_unlocked()) {
        log_warning(TAG, "The RecordStore %s header is invalid", _path.c_str());
        return false;
    }

    // Check alignment if required
    if (check_alignment && ! is_aligned_unlocked()) {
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

// --------------------------------------------------
// Append records
// --------------------------------------------------
template <typename T>
bool RecordStore<T>::append(const T& record) {
    std::lock_guard<std::mutex> lock{_mutex};
    return append_unlocked(&record, 1);
}
    // return append(&record, 1);

template <typename T>
bool RecordStore<T>::append(const T* records, std::size_t count) {
    std::lock_guard<std::mutex> lock{_mutex};
    return append_unlocked(records, count);
}

template <typename T>
bool RecordStore<T>::append_unlocked(const T* records, std::size_t count) {
    if (! validate_request(records, count, true)) {
        return false;
    }
    if (count == 0) {
        return true;
    }

    const std::size_t bytes_to_write = count * sizeof(T);
    auto file = open_existing_file(O_WRONLY | O_APPEND);
    if (!file.is_valid()) {
        return false;
    }

    const ssize_t bytes_written = ::write(
        file.get(),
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
    } else if (static_cast<std::size_t>(bytes_written) != bytes_to_write) {
        log_error(TAG, "Incomplete write, bytes written %zd, should be %zu",
            bytes_written, bytes_to_write
        );
    } else {
        written = true;
        log_debug(TAG, "Successful write, %zu records", record_count_unlocked());
    }

    const bool closed = file.close();

    return written && closed;
}

// --------------------------------------------------
// Read records
// --------------------------------------------------
template <typename T>
ssize_t RecordStore<T>::first(T* records, std::size_t count) const {
    std::lock_guard<std::mutex> lock{_mutex};
    return read_unlocked(0, records, count);
}

template <typename T>
ssize_t RecordStore<T>::last(T* records, std::size_t count) const {
    std::lock_guard<std::mutex> lock{_mutex};
    std::size_t rec_count = record_count_unlocked();
    std::size_t start_index = count > rec_count ? 0 : rec_count - count;
    return read_unlocked(start_index, records, count);
}

template <typename T>
bool RecordStore<T>::seek(int fd, off_t offset) const {
    off_t pos = ::lseek(fd, offset, SEEK_SET);
    if (pos < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Error seeking '%s' offset %" PRIdMAX,
             _path.c_str(),
             static_cast<intmax_t>(offset)
        );
    } else if (pos != offset) {
        log_error(TAG, 
            "Error seeking '%s' requested %" PRIdMAX ", actual %" PRIdMAX,
             _path.c_str(),
             static_cast<intmax_t>(offset),
             static_cast<intmax_t>(pos)
        );
    }
    return pos >= 0 && pos == offset;
}

template <typename T>
ssize_t RecordStore<T>::read(
    std::size_t start_index, 
    T* records, 
    std::size_t count
) const {
    std::lock_guard<std::mutex> lock{_mutex};
    return read_unlocked(start_index, records, count);
}

template <typename T>
ssize_t RecordStore<T>::read_unlocked(
    std::size_t start_index, 
    T* records, 
    std::size_t count
) const {
    if (! validate_request(records, count)) {
        return -1;
    }

    // Check the start index against the number of available records
    const std::size_t rec_count = record_count_unlocked();
    log_trace(TAG, "records %zu start-index %zu count %zu", rec_count, start_index, count);
    if (start_index > rec_count) {
        log_warning(TAG, "Start index %zu greater than the number of records %zu", start_index, rec_count);
        return -1;
    }
    if (start_index == rec_count || count == 0) {
        return 0;
    }

    // Clamp the count, calculate the offset
    const std::size_t available = std::min(rec_count - start_index, count);
    const off_t offset = header_size() + start_index * record_size();
    const std::size_t bytes_to_read = available * sizeof(T);

    // Attempt to open and seek
    auto file = open_existing_file(O_RDONLY);
    if (!file.is_valid()) {
        return -1;
    }

    // seek
    if (!seek(file.get(), offset)) {
        return -1;
    }

    // Now we can read the records
    const ssize_t bytes_read = ::read(file.get(), records, bytes_to_read); 
    if (bytes_read < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Cannot read '%s'",
             _path.c_str()
        );
    } else if (static_cast<std::size_t>(bytes_read) != bytes_to_read) {
        log_warning(TAG, "Incomplete read, bytes read %zd, should be %zu", 
            bytes_read, bytes_to_read);
    } else {
        log_trace(TAG, "Read: %zd requested: %zu", bytes_read, bytes_to_read);
    }

    const bool closed = file.close();
    if (bytes_read < 0 || !closed) {
        return -1;
    }

    return bytes_read / record_size();    
}

// --------------------------------------------------
// Recovery
// --------------------------------------------------
template <typename T>
bool RecordStore<T>::recover() {
    std::lock_guard<std::mutex> lock{_mutex};
    return recover_unlocked();
}

template <typename T>
bool RecordStore<T>::recover_unlocked() {
    // is it a valid file, with the correct size?
    const size_t filesize = file_size_unlocked();
    log_trace(TAG, "file %zu header %zu", filesize, header_size()); 
    if (filesize < header_size()) {
        return false;
    }
    // is it already aligned?
    const std::size_t datasize = filesize - header_size();
    const std::size_t records = datasize / record_size();
    const std::size_t remainder = datasize % record_size();
    log_trace(TAG, "data %zu recs %zu remainder %zu", 
                datasize, records, remainder);    
    // valid header?
    if (!is_header_valid_unlocked()) {
        return false;
    }
    // already aligned?
    if (remainder == 0) {
        return true;     
    }

    // Truncate it
    const size_t to_size = filesize - remainder;
    const int result = ::truncate(_path.c_str(), static_cast<off_t>(to_size));
    if (result < 0) {
        const int error = errno;
        log_error_with_errno(TAG, error, 
            "Truncate failed '%s', requested size %zu",
             _path.c_str(),
             to_size
        );
        return false;
    }

    log_info(TAG, "Recovered: %s, discarded %zu bytes, retained %zu records",
        _path.c_str(), remainder, records
    );
    return true;
}
