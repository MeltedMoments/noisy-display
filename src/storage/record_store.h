// record_store.h
#pragma once

#include <string>
#include <cstdint>
#include <mutex>

#include "record_file_header.h"
#include "file_descriptor.h"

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
    ssize_t first(T* records, std::size_t count) const;
    ssize_t last(T* records, std::size_t count) const;    

    bool recover();
private:
    static constexpr char TAG[] = "RecordStore";    // Logging
    mutable std::mutex _mutex {};
    std::string _path;
    uint32_t _record_type;
    uint16_t _record_version;

    FileDescriptor open_existing_file(int oflag) const;
    bool write_header(int fd) const;
    bool read_header(int fd, RecordFileHeader& header) const;
    bool is_header_valid(const RecordFileHeader& header) const;

    bool validate_request(const T* records, std::size_t count, bool check_alignment = false) const;
    bool seek(int fd, off_t offset) const;

    // non-locking helpers
    std::size_t file_size_unlocked() const;
    std::size_t record_count_unlocked() const;
    bool is_aligned_unlocked() const;
    bool read_header_unlocked(RecordFileHeader& header) const;
    bool is_header_valid_unlocked() const;
    bool exists_unlocked() const;
    bool create_unlocked();
    bool remove_unlocked();
    bool append_unlocked(const T* records, std::size_t count);
    ssize_t read_unlocked(std::size_t start_index, T* records, std::size_t count) const;
    bool recover_unlocked();
};

#include "record_store.tpp"
