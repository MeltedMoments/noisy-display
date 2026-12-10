// climate.h
#pragma once

#include <string>

struct ClimateSensorConfig {
    const char* sensor;
    int sda_pin;
    int scl_pin;
};

struct CurrentClimate {
    bool available;
    const char* sensor;
    double temperature;
    double humidity;
    time_t last_retrieved;
};

bool setup_climate_sensor(const ClimateSensorConfig& climate_config);
void update_climate();
bool get_current_climate(CurrentClimate& result);
bool is_climate_ready();
