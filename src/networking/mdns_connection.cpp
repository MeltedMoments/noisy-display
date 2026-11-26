// mdns_connection.cpp

#include <ESPmDNS.h>
#include "mdns_connection.h"

bool setup_mdns(const char* board_name) {
    if (!MDNS.begin(board_name)) {
        Serial.println("Error setting up mDNS responder!");
        return false;
    }
    Serial.println("mDNS responder started");

    // // Start tcp (http) server
    // server.begin();
    // Serial.println("TCP server started");

    // Add service to MDNS-SD
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS service added");

    return true;
}

