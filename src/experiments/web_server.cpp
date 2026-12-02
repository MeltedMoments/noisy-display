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
#include "status_page.h"

constexpr unsigned long HEARTBEAT_INTERVAL_MS = 2000;
WebServer server(80);
bool services_started = false;
bool led_state = false;
constexpr uint8_t pixel_pin = BOARD_LED_PIN;
// constexpr int BOARD_LED_PIN = 38;

const char* board_name() {
    return BOARD_NAME;
}

Adafruit_NeoPixel pixel(
    1, pixel_pin, NEO_GRB + NEO_KHZ800
);
static uint32_t ColorBlack = pixel.Color(0, 0, 0);
static uint32_t ColorRed = pixel.Color(255, 0, 0);
static uint32_t ColorPurple = pixel.Color(255, 0, 255);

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
    server.send(200, "text/html", index_page());
    // server.send(200, "text/plain", "Hello from ESP32");
}

void handle_uptime() {
    Serial.println("GET /uptime");
    server.send(200, "text/plain", String(millis()));
}

void handle_status() {
    Serial.println("GET /api/status");
    JsonDocument doc;

    JsonObject board = doc["board"].to<JsonObject>();
    board["name"] = board_name();
    board["uptime_ms"] = millis();
    board["led_on"] = led_state; 

    JsonObject wifi = doc["wifi"].to<JsonObject>();
    wifi["wifi_connected"] = WiFi.isConnected();
    wifi["ssid"] = WiFi.SSID();
    wifi["rssi"] = WiFi.RSSI();
    wifi["ip"] = WiFi.localIP().toString(); 
    wifi["auto_reconnect"] = WiFi.getAutoReconnect();

    uint64_t bytes = ESP.getFlashChipSize();
    JsonObject memory = doc["memory"].to<JsonObject>();
    memory["flash_bytes"] = bytes;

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

    JsonDocument request;
    DeserializationError error = 
        deserializeJson(request, server.arg("plain"));
    if (error) {
        handle_bad_request("invalid JSON");
        return;
    }

    if (! request["on"].is<bool>()) {
        handle_bad_request("missing or invalid parameter: 'on'");
        return;
    }

    // String state = server.arg(led_arg);
    // led_state = (state == "true") ? true : false;
    led_state = request["on"].as<bool>();
    set_pixel(led_state);

    JsonDocument doc;
    doc["led_on"] = led_state;

    send_json(doc);
}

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
    led_state = false;
    set_pixel(led_state);
}

void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void start_web_server() {
    server.begin();
    Serial.println("HTTP server started");
}

void handle_network_services() {
    if (! is_network_ready()) {
        return;
    }
    
    if (! services_started) {
        start_web_server();
        setup_mdns(board_name());
        services_started = true;
    }

    server.handleClient();
}

void loop() {
    heartbeat();
    handle_network_services();
}
