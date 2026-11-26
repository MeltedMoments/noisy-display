// wifi_connection.h

#include <atomic>
#include <Arduino.h>
// #include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "wifi_config.h"
#include "wifi_connection.h"

// WebServer server(80);

static const char *html_page = R"raw(
<!DOCTYPE html>
<html>
<head>
    <title>ESP-IDF: ESP32 Web Server</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
</head>
<body>
    <h1>ESP-IDF: ESP32 Web Server</h1>
    <p>Hello from ESP32!</p>
</body>
</html>
)raw";

// bool setup_mdns(const char* board_name) {
//     if (!MDNS.begin(board_name)) {
//         Serial.println("Error setting up mDNS responder!");
//         return false;
//     }
//     Serial.println("mDNS responder started");

//     // // Start tcp (http) server
//     // server.begin();
//     // Serial.println("TCP server started");

//     // Add service to MDNS-SD
//     MDNS.addService("http", "tcp", 80);
//     Serial.println("mDNS service added");

//     return true;
// }

void begin_wifi() {
    Serial.println("Waiting for WiFi connection");
    Serial.printf("Connecting to ");
    Serial.println(WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
}

void wifi_station_connected(WiFiEvent_t event, WiFiEventInfo_t info){
    Serial.println("Connected to AccessPoint!");
}

void wifi_got_ip(WiFiEvent_t event, WiFiEventInfo_t info){
    Serial.printf("WiFi connected. IP: ");
    Serial.println(WiFi.localIP());

    network_ready = true;
    // setup_mdns();
}

void wifi_disconnected(WiFiEvent_t event, WiFiEventInfo_t info){
    Serial.println("Disconnected from AccessPoint");
    Serial.printf("WiFi connection lost. Reason: ");
    Serial.println(info.wifi_sta_disconnected.reason);
    
    network_ready = false;
    // Serial.println("Reconnecting...");
    // begin_wifi();
}

// void send_json(JsonDocument doc) {
//     String json;
//     serializeJsonPretty(doc, json);

//     server.send(200, "application/json", json);
// }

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
