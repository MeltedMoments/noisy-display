// record_store.h
#pragma once

#include <string>
#include <cstddef>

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

private:
    std::string _path;
    uint32_t _record_type;
    uint16_t _record_version;
};
