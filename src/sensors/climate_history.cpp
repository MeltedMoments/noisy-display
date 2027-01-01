// climate_history.cpp

#include <Arduino.h>
#include "climate_history.h"
#include "utilities/circular_buffer.h"
#include "storage/record_store.h"
#include "records/climate_sample.h"
#include "logging/logger.h"

static constexpr char TAG[] = "ClimateHistory";    // Logging
static constexpr char CLIMATE_HISTORY_PATH[] = "/littlefs/climate_history.bin";
// Capacity: 1-hour at 15-sec intervals
static constexpr std::size_t HISTORY_CAPACITY = 240;   

static CircularBuffer<ClimateSample, HISTORY_CAPACITY> history;

static RecordStore<ClimateSample> climate_store {
    CLIMATE_HISTORY_PATH,
    static_cast<uint32_t>(RecordType::Climate),
    CLIMATE_RECORD_VERSION
};

static bool persistent_storage_ready = false;

static bool restore_history() {
    if (!persistent_storage_ready) {
        log_error(TAG, "Persistent climate history unavailable");
        return false;
    }

    ClimateSample readings[HISTORY_CAPACITY] {};

    const ssize_t count = climate_store.last(readings, HISTORY_CAPACITY);
    if (count < 0) {
        log_error(TAG, "Could not retrieve climate history");
        return false;
    }

    history.clear();

    for (std::size_t i = 0; i < count; i++) {
        history.push(readings[i]);
    }

    log_info(TAG, "Restored %d climate samples", count);
    return true;
}


bool setup_climate_history() {
    persistent_storage_ready = climate_store.exists()
        ? climate_store.recover()
        : climate_store.create();
    
    if (!persistent_storage_ready) {
        log_error(TAG, "Persistent climate history unavailable");
        return false;
    }

    log_info(TAG, "Persistent climate history ready: %zu records",
        climate_store.record_count());
    return restore_history();
}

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
    history.push(sample);
    if (persistent_storage_ready) {
        if (!climate_store.append(sample)) {
            log_error(TAG, "Failed to record climate sample");
        }
    }
}


bool get_climate_sample(std::size_t index, ClimateSample& sample) {
    return history.get(index, sample);
}


// Careful prints everything! for debugging only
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
