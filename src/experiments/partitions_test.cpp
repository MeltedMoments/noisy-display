// partitions_test.cpp

#include <Arduino.h>
#include "heartbeat.h"
#include <esp_partition.h>

void print_partitions() {
    esp_partition_iterator_t it = esp_partition_find(
        ESP_PARTITION_TYPE_ANY,
        ESP_PARTITION_SUBTYPE_ANY,
        nullptr
    );

    while (it != nullptr) {
        const esp_partition_t* partition =
            esp_partition_get(it);

        Serial.printf(
            "%-16s  type=0x%02x  subtype=0x%02x"
            "  offset=0x%08lx  size=%lu KB\n",
            partition->label,
            static_cast<unsigned>(partition->type),
            static_cast<unsigned>(partition->subtype),
            static_cast<unsigned long>(partition->address),
            static_cast<unsigned long>(partition->size / 1024)
        );

        it = esp_partition_next(it);
    }
}


void setup() {
  Serial.begin(115200);
  setup_heartbeat();
  delay(5000);
  
  print_partitions();
}
 
void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
}