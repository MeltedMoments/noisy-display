// climate.cpp

#include <Arduino.h>
#include <Adafruit_AHTX0.h>
#include "climate.h"

constexpr char* AHT20 = "aht20";
constexpr unsigned long CLIMATE_INTERVAL_MS = 2 * 1000;

// // Comfort calculation
// constexpr float IDEAL_TEMPERATURE   = 23.0;
// constexpr float IDEAL_HUMIDITY      = 45.0;
// constexpr float TEMPERATURE_PENALTY = 4.0;
// constexpr float HUMIDITY_PENALTY    = 0.9;

static Adafruit_AHTX0 aht;
static uint32_t  last_climate_time = 0;
static double current_temperature;
static double current_humidity;
static bool climate_ready = false;
static bool have_climate_reading = false;

bool setup_aht(const ClimateSensorConfig& climate_config) {
    // Set up the AHT20
    Wire.begin(climate_config.sda_pin, climate_config.sda_pin);
    Wire.setTimeOut(100);
    climate_ready = aht.begin(&Wire);
    if (! climate_ready) {
        Serial.println("AHT20 init failed");
        return false;
    }
    Serial.println("AHT20 ready");
    return true;
}

bool setup_climate_sensor(const ClimateSensorConfig& climate_config) {
    if (climate_config.sensor == AHT20) {
        return setup_aht(climate_config);
    }

    Serial.printf("Unknown climate sensor %s\r\n", climate_config.sensor);
    return false;
}

void read_climate() {
    unsigned long now = millis();
    if (now - last_climate_time < CLIMATE_INTERVAL_MS) {
        return;
    }

    sensors_event_t humidity;
    sensors_event_t temperature;
    aht.getEvent(&humidity, &temperature);
    current_temperature = temperature.temperature;
    current_humidity = humidity.relative_humidity;
    have_climate_reading = true;
    last_climate_time = now;
}
