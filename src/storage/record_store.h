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
    ) : _path {path}
    {}

    const char* path() const;
    uint32_t record_type() const;
    uint16_t record_version() const;

private:
    const char* _path;
};

template <typename T>
const char* RecordStore<T>::path() const {
    return _path; 
}
