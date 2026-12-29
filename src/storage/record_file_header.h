// record_file_header.h
#pragma once

#include <array>
#include <cinttypes>

inline constexpr uint32_t RECORD_HEADER_VERSION = 1;
inline constexpr std::array<char, 4> MAGIC {'R', 'S', 'T', 'R'};

struct RecordFileHeader {
    std::array<char, 4> magic;
    uint16_t header_version;        // determined by and internal to storage module
    uint16_t record_version;        // determined by app using storage module 
    uint32_t record_type;
    uint32_t record_size;
};
static_assert(
    sizeof(RecordFileHeader) == 16,
    "Unexpected RecordFileHeader size"
);
