// climate_sample.h
#pragma once

#include <cstdint>
#include "records/record_types.h"

inline constexpr auto CLIMATE_RECORD_TYPE = RecordType::Climate;
inline constexpr uint16_t CLIMATE_RECORD_VERSION = 1;

// Increment CLIMATE_RECORD_VERSION if the binary layout
// or interpretation of ClimateSample changes
struct ClimateSample {
    uint32_t timestamp;
    float temperature;
    float humidity;
};

static_assert(sizeof(ClimateSample) == 12);
