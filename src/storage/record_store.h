// record_store.h
#pragma once

#include <cstddef>

template <typename T>
class RecordStore {
public:
    explicit RecordStore(
        const char* path,
        uint32_t record_type,
        uint16_t record_version
    ) : _path {path},
        _record_type {record_type},
        _record_version {record_version},
        _record_size  {sizeof(T)}
    {}

    const char* path() const;
    uint32_t record_type() const;
    uint16_t record_version() const;
    uint32_t record_size() const;

private:
    const char* _path;
    uint32_t _record_type;
    uint16_t _record_version;
    uint32_t _record_size;
};

template <typename T>
const char* RecordStore<T>::path() const {
    return _path; 
}

template <typename T>
uint32_t RecordStore<T>::record_type() const {
    return _record_type; 
}

template <typename T>
uint16_t RecordStore<T>::record_version() const {
    return _record_version; 
}

template <typename T>
uint32_t RecordStore<T>::record_size() const {
    return _record_size; 
}
