// climate.cpp

#include <Arduino.h>
#include <Adafruit_AHTX0.h>        
#include <Wire.h>
#include "climate.h"
#include "time_service.h"
#include "utilities/logger_esp32.h"

static constexpr const char* AHT20 = "aht20";
static constexpr unsigned long CLIMATE_INTERVAL_MS = 15 * 1000;

static constexpr char TAG[] = "Climate";    // Logging

static Adafruit_AHTX0 aht;

static CurrentClimate current_climate = {};
static ClimateSensorConfig sensor_config = {};

static bool climate_ready = false;
static bool retrieval_attempted = false;
static bool have_climate_reading = false;
static uint32_t  last_climate_attempt_ms = 0;

static bool setup_aht(const ClimateSensorConfig& config) {
    // Set up the AHT20
    Wire.begin(config.sda_pin, config.scl_pin);
    Wire.setTimeOut(100);
    climate_ready = aht.begin(&Wire);
    if (! climate_ready) {
        log_error(TAG, "AHT20 init failed");
        Serial.println("AHT20 init failed");
        return false;
    }

    sensor_config = config;        // keep a copy??

    log_info(TAG, "AHT20 ready");
    Serial.println("AHT20 ready");
    return true;
}

bool is_climate_ready() {
    return climate_ready;
}

bool setup_climate_sensor(const ClimateSensorConfig& sensor_config) {
    if (strcmp(sensor_config.sensor, AHT20) == 0) {
        return setup_aht(sensor_config);
    }

    log_error(TAG, "Unknown climate sensor %s", sensor_config.sensor);
    Serial.printf("Unknown climate sensor %s\r\n", sensor_config.sensor);
    return false;
}

static bool retrieve_climate_reading(CurrentClimate& result) {
    unsigned long now = millis();
    if (have_climate_reading &&
        now - last_climate_attempt_ms < CLIMATE_INTERVAL_MS) {
        result = current_climate;
        return false;
    }

    sensors_event_t humidity;
    sensors_event_t temperature;
    result.available = aht.getEvent(&humidity, &temperature);
    result.sensor = sensor_config.sensor;
    result.temperature = temperature.temperature;
    result.humidity = humidity.relative_humidity;
    result.last_retrieved = 
        is_time_valid() ? time(nullptr) : 0;
    last_climate_attempt_ms = now;

    current_climate = result;
    return true;
}

bool update_climate() {
    if (! climate_ready || ! is_time_valid()) {
        return false;
    }

    const uint32_t now = millis();
    if (retrieval_attempted &&
        now - last_climate_attempt_ms < CLIMATE_INTERVAL_MS) {
        return false;
    }

    retrieval_attempted = true;
    last_climate_attempt_ms = now;

    sensors_event_t humidity {};
    sensors_event_t temperature {};

    if (! aht.getEvent(&humidity, &temperature)) {
        log_error(TAG, "Climate retrieval failed");
        Serial.println("Climate retrieval failed");
        return false;
    }

    CurrentClimate reading {};

    reading.sensor = sensor_config.sensor;
    reading.available = true;
    reading.temperature = temperature.temperature;
    reading.humidity = humidity.relative_humidity;
    reading.last_retrieved = 
        is_time_valid() ? time(nullptr) : 0;

    current_climate = reading;
    log_debug(TAG, "Temperature: %f Humidity %f", 
            current_climate.temperature, 
            current_climate.humidity);
    have_climate_reading = true;
    return true;
}

bool get_current_climate(CurrentClimate& result) {
    if (! have_climate_reading) {
        result = {};
        return false;
    }

    result = current_climate;
    return true;
}


unsigned long climate_sample_interval_ms() {
    return CLIMATE_INTERVAL_MS;
}