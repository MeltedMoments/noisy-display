// climate.h
#pragma once

#include <string>

struct ClimateSensorConfig {
    std::string sensor;
    int sda_pin;
    int scl_pin;
};

struct CurrentClimate {
    bool available;
    std::string sensor;
    double temperature;
    double humidity;
    double comfort;
    std::string comfort_text;
    time_t last_retrieved;
};

bool setup_climate_sensor(const ClimateSensorConfig& climate_config);
bool get_current_climate(CurrentClimate& result);
bool is_climate_ready();
