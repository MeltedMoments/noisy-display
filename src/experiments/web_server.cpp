// web_server.cpp

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include "secrets.h"
#include "heartbeat.h"
#include "wifi_connection.h"
#include "mdns_connection.h"
#include "time_service.h"
#include "openweather.h"
#include "climate.h"

constexpr unsigned long OPENWEATHER_REQUEST_INTERVAL_MS = 3 * 60 * 1000;
constexpr float AMSTERDAM_LATITUDE = 52.37;
constexpr float AMSTERDAM_LONGITUDE = 4.9;
// See https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv#L318
constexpr char LOCAL_TIMEZONE[] = "CET-1CEST,M3.5.0,M10.5.0/3";

constexpr unsigned long HEARTBEAT_INTERVAL_MS = 2000;
constexpr uint8_t pixel_pin = BOARD_LED_PIN;

constexpr uint8_t sda_pin = BOARD_SDA_PIN;
constexpr uint8_t scl_pin = BOARD_SCL_PIN;

// constexpr int BOARD_LED_PIN = 38;

static WebServer server(80);
static bool services_started = false;
static bool led_state = false;
static bool climate_sensor_available = false;

static Adafruit_NeoPixel pixel(
    1, pixel_pin, NEO_GRB + NEO_KHZ800
);
static uint32_t ColorBlack = pixel.Color(0, 0, 0);
static uint32_t ColorRed = pixel.Color(255, 0, 0);
static uint32_t ColorPurple = pixel.Color(255, 0, 255);

static const char* board_name() {
    return BOARD_NAME;
}

static void set_pixel(bool led_on) {
    if (led_on) {
        pixel.setPixelColor(0, ColorPurple);
    } else {
        pixel.setPixelColor(0, ColorBlack);
    }
    pixel.show();
}

static void send_json(JsonDocument doc) {
    String json;
    serializeJsonPretty(doc, json);

    server.send(200, "application/json", json);
}

static void handle_not_found() {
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

static void handle_bad_request(String msg) {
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

static void handle_root() {
    Serial.println("GET /");
    File file = LittleFS.open("/index.html", "r");
    if (! file) {
        server.send(404, "text/plain", "index.html not found");
        return;
    }
    server.streamFile(file, "text/html");
    file.close();
}

// static void handle_root() {
//     Serial.println("GET /");
//     server.send(200, "text/html", index_page());
//     // server.send(200, "text/plain", "Hello from ESP32");
// }

static void handle_uptime() {
    Serial.println("GET /uptime");
    server.send(200, "text/plain", String(millis()));
}

static void parse_weather(JsonDocument& doc) {
    CurrentWeather result = {};
    if (get_current_weather(result)) {
        JsonObject weather = doc["weather"].to<JsonObject>();
        weather["timezone"] = result.timezone;
        weather["temperature"] = result.temperature;
        weather["feels_like"] = result.feels_like;
        weather["condition"] = result.condition;
        weather["description"] = result.description;
        weather["icon"] = result.icon;
        if (result.last_retrieved != 0) {
            weather["last_retrieved"] = result.last_retrieved;
        } else {
            weather["last_retrieved"] = nullptr;
        }
    }
}

static void parse_climate(JsonDocument& doc) {
    CurrentClimate result = {};
    get_current_climate(result);

    JsonObject climate = doc["climate"].to<JsonObject>();
    climate["available"] = result.available;
    climate["sensor"] = result.sensor;
    climate["temperature"] = result.temperature;
    climate["humidity"] = result.humidity;
    climate["last_retrieved"] = result.last_retrieved;
}

static void handle_status() {
    Serial.println("GET /api/status");
    JsonDocument doc;

    // Board
    JsonObject board = doc["board"].to<JsonObject>();
    board["name"] = board_name();
    board["uptime_ms"] = millis();
    board["led_on"] = led_state; 

    // WiFi
    JsonObject wifi = doc["wifi"].to<JsonObject>();
    wifi["wifi_connected"] = WiFi.isConnected();
    wifi["ssid"] = WiFi.SSID();
    wifi["rssi"] = WiFi.RSSI();
    wifi["ip"] = WiFi.localIP().toString(); 
    wifi["auto_reconnect"] = WiFi.getAutoReconnect();

    // Memory
    uint64_t bytes = ESP.getFlashChipSize();
    JsonObject memory = doc["memory"].to<JsonObject>();
    memory["flash_bytes"] = bytes;

    // Weather
    parse_weather(doc);
    // CurrentWeather result = {};
    // if (get_current_weather(result)) {
    //     JsonObject weather = doc["weather"].to<JsonObject>();
    //     weather["timezone"] = result.timezone;
    //     weather["temperature"] = result.temperature;
    //     weather["feels_like"] = result.feels_like;
    //     weather["condition"] = result.condition;
    //     weather["description"] = result.description;
    //     weather["icon"] = result.icon;
    //     if (result.last_retrieved != 0) {
    //         weather["last_retrieved"] = result.last_retrieved;
    //     } else {
    //         weather["last_retrieved"] = nullptr;
    //     }
    // }

    // Climate
    parse_climate(doc);
    // CurrentClimate climate = {};
    // get_current_climate(climate);
    // JsonObject weather = doc["weather"].to<JsonObject>();

    doc.shrinkToFit();
    send_json(doc);
}

static void handle_hello() {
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

static void handle_led() {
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

    led_state = request["on"].as<bool>();
    set_pixel(led_state);

    JsonDocument doc;
    doc["led_on"] = led_state;

    send_json(doc);
}

static void setup_server() {
    if (! LittleFS.begin(false)) {
        Serial.println("LittleFS mount failed");
        return;
    }

    server.on("/", HTTP_GET, handle_root);
    server.on("/uptime", HTTP_GET, handle_uptime);
    server.on("/api/status", HTTP_GET, handle_status);
    server.on("/api/hello", HTTP_GET, handle_hello);
    server.on("/api/led", HTTP_POST, handle_led);
    server.onNotFound(handle_not_found);
    // serve static pages from the root
    server.serveStatic("/", LittleFS, "/");

    server.begin();
    Serial.println("Web server started");
}


static void setup_climate() {
    static ClimateSensorConfig climate_config {
        "aht20",
        sda_pin,
        scl_pin
    };
    climate_sensor_available = setup_climate_sensor(climate_config);
}

void setup_sensors() {
    setup_climate();
}

void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    setup_wifi();
    setup_server();
    setup_sensors();

    pixel.begin();
    pixel.setBrightness(20);
    pixel.clear();
    pixel.show();
    led_state = false;
    set_pixel(led_state);
}

static void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

static void start_web_server() {
    server.begin();
    Serial.println("HTTP server started");
}

static void setup_weather_retrieval() {
    static WeatherTaskConfig weather_config {
        build_weather_url(
            AMSTERDAM_LATITUDE, 
            AMSTERDAM_LONGITUDE, 
            OPENWEATHER_API_KEY
        ),
        OPENWEATHER_REQUEST_INTERVAL_MS
    };
    setup_weather(weather_config);
}
    
static void handle_network_services() {
    if (! is_network_ready()) {
        return;
    }
    
    if (! services_started) {
        start_web_server();
        setup_mdns(board_name());
        setup_time(LOCAL_TIMEZONE);
        setup_weather_retrieval();
        services_started = true;
    }

    server.handleClient();
}

void loop() {
    heartbeat();
    handle_network_services();
}
