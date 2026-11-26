// web_server.cpp

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "wifi_config.h"
#include "heartbeat.h"
#include "wifi_connection.h"
#include "mdns_connection.h"

constexpr unsigned long HEARTBEAT_INTERVAL_MS = 2000;
WebServer server(80);
bool services_started = false;
bool led_state = false;
constexpr int ONBOARD_LED = 38;

const char* board_name() {
    return BOARD_NAME;
}

Adafruit_NeoPixel pixel(
    1, ONBOARD_LED, NEO_GRB + NEO_KHZ800
);
static uint32_t ColorBlack = pixel.Color(0, 0, 0);
static uint32_t ColorRed = pixel.Color(255, 0, 0);
static uint32_t ColorPurple = pixel.Color(255, 0, 255);

// static const char *html_page = R"raw(
// <!DOCTYPE html>
// <html>
// <head>
//     <title>ESP-IDF: ESP32 Web Server</title>
//     <meta name="viewport" content="width=device-width, initial-scale=1">
// </head>
// <body>
//     <h1>ESP-IDF: ESP32 Web Server</h1>
//     <p>Hello from ESP32!</p>
// </body>
// </html>
// )raw";


void set_pixel(bool led_on) {
    if (led_on) {
        pixel.setPixelColor(0, ColorPurple);
        // pixel.setPixelColor(0, pixel.Color(255, 0, 255));
    } else {
        pixel.setPixelColor(0, ColorBlack);
        // pixel.setPixelColor(0, pixel.Color(0, 0, 0));
    }
    pixel.show();
}

// bool setup_mdns() {
//     if (!MDNS.begin(board_name())) {
//         Serial.println("Error setting up mDNS responder!");
//         return false;
//     }
//     Serial.println("mDNS responder started");

void start_web_server() {
    // Start tcp (http) server
    server.begin();
    Serial.println("HTTP server started");
}

//     // Add service to MDNS-SD
//     MDNS.addService("http", "tcp", 80);
//     Serial.println("mDNS service added");

//     return true;
// }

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

//     setup_mdns();
// }

// void wifi_disconnected(WiFiEvent_t event, WiFiEventInfo_t info){
//     Serial.println("Disconnected from AccessPoint");
//     Serial.printf("WiFi connection lost. Reason: ");
//     Serial.println(info.wifi_sta_disconnected.reason);
    
//     Serial.println("Reconnecting...");
//     begin_wifi();
// }

void send_json(JsonDocument doc) {
    String json;
    serializeJsonPretty(doc, json);

    server.send(200, "application/json", json);
}

void handle_not_found() {
    String message = "Request Not Found\n\n";
    message += "URI: ";
    message += server.uri();
    message += "\nMethod: ";
    message += (server.method() == HTTP_GET) ? "GET" : "POST";
    message += "\nArguments: ";
    message += server.args();
    message += "\n";
    for (int i = 0; i < server.args(); i++) {
        message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
    }
    server.send(404, "text/plain", message);
}

void handle_bad_request(String msg) {
    String message = "Bad Request\n\n";
    message += "URI: ";
    message += server.uri();
    message += "\nMethod: ";
    message += (server.method() == HTTP_GET) ? "GET" : "POST";
    message += "\nError: ";
    message += msg;
    message += "\nArguments: ";
    message += server.args();
    message += "\n";
    for (int i = 0; i < server.args(); i++) {
        message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
    }
    server.send(400, "text/plain", message);
}

void handle_root() {
    Serial.println("GET /");
    server.send(200, "text/plain", "Hello from ESP32");
}

void handle_uptime() {
    Serial.println("GET /uptime");
    server.send(200, "text/plain", String(millis()));
}

void handle_status() {
    Serial.println("GET /api/status");
    JsonDocument doc;
    doc["board"] = board_name();
    doc["uptime_ms"] = millis();

    JsonObject wifi = doc["wifi"].to<JsonObject>();
    wifi["wifi_connected"] = WiFi.isConnected();
    wifi["ssid"] = WiFi.SSID();
    wifi["rssi"] = WiFi.RSSI();
    wifi["ip"] = WiFi.localIP().toString(); 
    wifi["auto_reconnect"] = WiFi.getAutoReconnect();

    uint64_t bytes = ESP.getFlashChipSize();
    JsonObject heap = doc["heap"].to<JsonObject>();
    heap["free_bytes"] = bytes;
    // heap["free_mb"] = bytes / 1024.0 / 1024.0;

    doc["led_on"] = led_state; 

    doc.shrinkToFit();
    send_json(doc);
}

void handle_hello() {
    Serial.println("GET /api/hello");
    String name_arg = "name";
    String name = "stranger";
    if (server.hasArg(name_arg)) {
        name = server.arg(name_arg);
    }

    JsonDocument doc;
    doc["uptime_ms"] = millis();
    String message = "Hello ";
    message += name;
    doc["message"] = message;

    send_json(doc);
}

void handle_led() {
    Serial.println("POST /api/led");
    String led_arg = "state";
    if (! server.hasArg(led_arg)) {
        handle_bad_request("missing parameter: 'state'");
        return;
    }

    String state = server.arg(led_arg);
    led_state = (state == "on") ? true : false;
    set_pixel(led_state);

    JsonDocument doc;
    doc["led_on"] = led_state;

    send_json(doc);
}

// void setup_wifi() {
//     // Delete old configuration
//     WiFi.disconnect(true);
//     delay(1000);

//     WiFi.onEvent(wifi_station_connected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_CONNECTED);
//     WiFi.onEvent(wifi_got_ip, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_GOT_IP);
//     WiFi.onEvent(wifi_disconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

//     begin_wifi();
// }

void setup_server() {
    server.on("/", HTTP_GET, handle_root);
    server.on("/uptime", HTTP_GET, handle_uptime);
    server.on("/api/status", HTTP_GET, handle_status);
    server.on("/api/hello", HTTP_GET, handle_hello);
    server.on("/api/led", HTTP_POST, handle_led);
    server.onNotFound(handle_not_found);
    server.begin();
    Serial.println("Web server started");
}

void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    setup_wifi();
    setup_server();
    pixel.begin();
    pixel.setBrightness(20);
    pixel.clear();
    pixel.show();
    set_pixel(led_state);
}

void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void loop() {
    heartbeat();
    if (! is_network_ready()) {
        return;
    }
    if (! services_started) {
        start_web_server();
        // setup_mdns(board_name());

        services_started = true;
    }
    server.handleClient();
}
