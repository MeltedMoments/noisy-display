// climate_history.h
#pragma once

#include "sensors/climate.h"
#include "records/climate_sample.h"

// // Change ClimateSample? change CLIMATE_RECORD_VERSION!
// struct ClimateSample {
//     uint32_t timestamp;
//     float temperature;
//     float humidity;
// };

bool setup_climate_history();
void clear_climate_history();
std::size_t climate_history_size();
std::size_t climate_history_capacity();
void record_climate_sample(const ClimateSample& climate);
bool get_climate_sample(std::size_t index, ClimateSample& sample);

void print_climate_history();       // temp debugging 
