// wifi_connection.h
#pragma once

// #include <Arduino.h>
// #include <ArduinoJson.h>
// #include <WiFi.h>
// #include <WebServer.h>
// #include <ESPmDNS.h>
// #include "wifi_config.h"

#include <atomic>

static std::atomic<bool> network_ready;

// WebServer server(80);
void setup_wifi();
bool is_network_ready();

// bool setup_mdns(const char* board_name);

// void begin_wifi() {
//     Serial.println("Waiting for WiFi connection");
//     Serial.printf("Connecting to ");
//     Serial.println(WIFI_SSID);
//     WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
// }

// void wifi_station_connected(WiFiEvent_t event, WiFiEventInfo_t info){
//     Serial.println("Connected to AccessPoint!");
// }

// void wifi_got_ip(WiFiEvent_t event, WiFiEventInfo_t info){
//     Serial.printf("WiFi connected. IP: ");
//     Serial.println(WiFi.localIP());

//     // setup_mdns();
// }

// void wifi_disconnected(WiFiEvent_t event, WiFiEventInfo_t info){
//     Serial.println("Disconnected from AccessPoint");
//     Serial.printf("WiFi connection lost. Reason: ");
//     Serial.println(info.wifi_sta_disconnected.reason);
    
//     Serial.println("Reconnecting...");
//     begin_wifi();
// }

// void send_json(JsonDocument doc) {
//     String json;
//     serializeJsonPretty(doc, json);

//     server.send(200, "application/json", json);
// }

//  {
//     // Delete old configuration
//     WiFi.disconnect(true);
//     delay(1000);

//     WiFi.onEvent(wifi_station_connected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_CONNECTED);
//     WiFi.onEvent(wifi_got_ip, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_GOT_IP);
//     WiFi.onEvent(wifi_disconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

//     begin_wifi();
// }
