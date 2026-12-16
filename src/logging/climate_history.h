// climate_history.h
#pragma once

// #include <string>
#include "sensors/climate.h"
// #include "utilities/circular_buffer.h"


struct ClimateSample {
    time_t timestamp;
    float temperature;
    float humidity;
};

void clear_climate_history();
std::size_t climate_history_size();
void record_climate_sample(const ClimateSample& climate);
bool get_climate_sample(std::size_t index, ClimateSample& sample);

void print_climate_history();       // temp debugging 
