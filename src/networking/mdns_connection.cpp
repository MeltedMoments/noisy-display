// mdns_connection.cpp

#include <ESPmDNS.h>
#include "mdns_connection.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "mDNS";    // Logging

bool setup_mdns(const char* board_name) {
    if (!MDNS.begin(board_name)) {
        log_error(TAG, "Error setting up mDNS responder!");
        return false;
    }
    log_info(TAG, "mDNS responder started");

    // Add service to MDNS-SD
    MDNS.addService("http", "tcp", 80);
    log_info(TAG, "mDNS service added");

    return true;
}

