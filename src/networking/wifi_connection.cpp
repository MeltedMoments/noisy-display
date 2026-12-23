// wifi_connection.cpp

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
// #include <WebServer.h>
// #include <ESPmDNS.h>
#include "wifi_config.h"
#include "wifi_connection.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "WiFi";    // Logging

static void begin_wifi() {
    log_info(TAG, "Waiting for WiFi connection");
    Serial.printf("Connecting to ");
    Serial.println(WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
}

static void wifi_station_connected(WiFiEvent_t event, WiFiEventInfo_t info){
    Serial.println("Connected to AccessPoint!");
}

static void wifi_got_ip(WiFiEvent_t event, WiFiEventInfo_t info){
    Serial.printf("WiFi connected. IP: ");
    Serial.println(WiFi.localIP());

    network_ready = true;
}

static void wifi_disconnected(WiFiEvent_t event, WiFiEventInfo_t info){
    Serial.println("Disconnected from AccessPoint");
    Serial.printf("WiFi connection lost. Reason: ");
    Serial.println(info.wifi_sta_disconnected.reason);
    
    network_ready = false;
}

void setup_wifi() {
    // Delete old configuration
    WiFi.disconnect(true);
    delay(1000);

    WiFi.setAutoReconnect(true);
    WiFi.onEvent(wifi_station_connected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_CONNECTED);
    WiFi.onEvent(wifi_got_ip, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_GOT_IP);
    WiFi.onEvent(wifi_disconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

    begin_wifi();
}

bool is_network_ready() {
    return network_ready.load();
}
