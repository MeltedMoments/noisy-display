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
void update_climate_history(CurrentClimate& climate);
void print_climate_history();
// get_climate_history();
