// record_store.h
#pragma once

#include <string>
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
        _record_version {record_version}
    {}

    static constexpr std::size_t record_size() {return sizeof(T);}
    const char* path() const;
    uint32_t record_type() const;
    uint16_t record_version() const;

private:
    std::string _path;
    uint32_t _record_type;
    uint16_t _record_version;
};

template <typename T>
const char* RecordStore<T>::path() const {
    return _path.c_str(); 
}

template <typename T>
uint32_t RecordStore<T>::record_type() const {
    return _record_type; 
}

template <typename T>
uint16_t RecordStore<T>::record_version() const {
    return _record_version; 
}

// template <typename T>
// constexpr std::size_t record_size() {
//     return sizeof(T); 
// }
