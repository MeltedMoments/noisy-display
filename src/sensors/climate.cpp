// climate.cpp

#include <Arduino.h>
#include <Adafruit_AHTX0.h>        
#include <Wire.h>
#include "climate.h"
#include "time_service.h"


constexpr const char* AHT20 = "aht20";
constexpr unsigned long CLIMATE_INTERVAL_MS = 15 * 1000;

// // Comfort calculation
// constexpr float IDEAL_TEMPERATURE   = 23.0;
// constexpr float IDEAL_HUMIDITY      = 45.0;
// constexpr float TEMPERATURE_PENALTY = 4.0;
// constexpr float HUMIDITY_PENALTY    = 0.9;

static Adafruit_AHTX0 aht;
static uint32_t  last_climate_time = 0;
static CurrentClimate current_climate = {};
static ClimateSensorConfig climate_config = {};
// static double current_temperature;
// static double current_humidity;
static bool climate_ready = false;
static bool have_climate_reading = false;

static bool setup_aht(const ClimateSensorConfig& config) {
    // Set up the AHT20
    Wire.begin(config.sda_pin, config.scl_pin);
    Wire.setTimeOut(100);
    climate_ready = aht.begin(&Wire);
    if (! climate_ready) {
        Serial.println("AHT20 init failed");
        return false;
    }

    climate_config = config;        // keep a copy??
    Serial.println("AHT20 ready");
    return true;
}

bool is_climate_ready() {
    return climate_ready;
}

bool setup_climate_sensor(const ClimateSensorConfig& climate_config) {
    if (climate_config.sensor == AHT20) {
        return setup_aht(climate_config);
    }

    Serial.printf("Unknown climate sensor %s\r\n", climate_config.sensor);
    return false;
}

static bool retrieve_climate_reading(CurrentClimate& result) {
    unsigned long now = millis();
    if (now - last_climate_time < CLIMATE_INTERVAL_MS) {
        result = current_climate;
        return false;
    }

    sensors_event_t humidity;
    sensors_event_t temperature;
    result.available = aht.getEvent(&humidity, &temperature);
    // result.available = true;
    result.sensor = climate_config.sensor;
    result.temperature = temperature.temperature;
    result.humidity = humidity.relative_humidity;
    // Serial.printf("Temp %f\r\n", result.temperature);
    result.last_retrieved = 
        is_time_valid() ? time(nullptr) : 0;
    last_climate_time = now;

    current_climate = result;
    return true;
}


bool get_current_climate(CurrentClimate& result) {
    if (! climate_ready) {
        result.available = false;
        return false;
    }

    retrieve_climate_reading(result);
    return true;
}


    // unsigned long now = millis();
    // if (now - last_climate_time < CLIMATE_INTERVAL_MS) {
    //     return;
    // }

    // sensors_event_t humidity;
    // sensors_event_t temperature;
    // aht.getEvent(&humidity, &temperature);
    // result.sensor = climate_config.sensor;
    // result.temperature = temperature.temperature;
    // result.humidity = humidity.relative_humidity;
    // have_climate_reading = true;
    // last_climate_time = now;
