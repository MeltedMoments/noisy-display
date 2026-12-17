// climate_history.cpp

#include <Arduino.h>
#include "climate_history.h"
#include "utilities/circular_buffer.h"

constexpr std::size_t HISTORY_CAPACITY = 240;   // 1-hour at 15-sec intervals

static CircularBuffer<ClimateSample, HISTORY_CAPACITY> history;

void clear_climate_history() {
    history.clear();
}


std::size_t climate_history_size() {
    return history.size();
}


std::size_t climate_history_capacity() {
    return HISTORY_CAPACITY;
}


void record_climate_sample(const ClimateSample& sample) {
    // ClimateSample sample {};
    // sample.timestamp = climate.last_retrieved;
    // sample.temperature = climate.temperature;
    // sample.humidity = climate.humidity;
    history.push(sample);
}


bool get_climate_sample(std::size_t index, ClimateSample& sample) {
    return history.get(index, sample);
}


// Careful prints everything!
void print_climate_history() {
    ClimateSample actual {};
    for (int i=0; i < history.size(); i++) {
        history.get(i, actual);
        Serial.printf("[%d]: temp %f humidity %f at %ld\r\n", 
            i, 
            actual.temperature, 
            actual.humidity,
            actual.timestamp
        );
    }
}
