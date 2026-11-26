// wifi_connection.h
#pragma once

#include <atomic>

static std::atomic<bool> network_ready;

void setup_wifi();
bool is_network_ready();