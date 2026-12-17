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
    float temperature;
    float humidity;
    time_t last_retrieved;
};

bool setup_climate_sensor(const ClimateSensorConfig& climate_config);
bool update_climate();
bool get_current_climate(CurrentClimate& result);
bool is_climate_ready();
unsigned long climate_sample_interval_ms();
