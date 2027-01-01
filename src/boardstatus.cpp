// boardstatus.cpp

#include <cmath>
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>

#include "secrets.h"
#include "services/time_service.h"
#include "networking/web_server.h"
#include "networking/wifi_connection.h"
#include "networking/mdns_connection.h"
#include "clients/openweather.h"
#include "sensors/climate.h"
#include "sensors/climate_history.h"
#include "LittleFS.h"
// #include "services/littlefs_service.h"
#include "utilities/heartbeat.h"
#include "logging/logger.h"

static constexpr char TAG[] = "BoardStatus";    // Logging

static constexpr uint32_t OPENWEATHER_REQUEST_INTERVAL_MS = 10UL * 60 * 1000;
static constexpr float AMSTERDAM_LATITUDE = 52.37;
static constexpr float AMSTERDAM_LONGITUDE = 4.9;
// See https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv#L318
static constexpr char LOCAL_TIMEZONE[] = "CET-1CEST,M3.5.0,M10.5.0/3";

static constexpr unsigned long HEARTBEAT_INTERVAL_MS = 2000;
static constexpr uint8_t pixel_pin = BOARD_LED_PIN;

static constexpr uint8_t sda_pin = BOARD_SDA_PIN;
static constexpr uint8_t scl_pin = BOARD_SCL_PIN;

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


static double round_to_2dp(double value) {
    return std::round(value * 100.0) / 100.0;
}

static void handle_uptime() {
    log_verbose(TAG, "GET /uptime");
    get_web_server().send(200, "text/plain", String(millis()));
}


static void parse_memory(JsonDocument& doc) {
    JsonObject memory = doc["memory"].to<JsonObject>();

    memory["flash_bytes"] = ESP.getFlashChipSize();
    memory["heap_free_bytes"] = ESP.getFreeHeap();
    memory["heap_min_free_bytes"] = ESP.getMinFreeHeap();
    memory["heap_largest_free_block_bytes"] = ESP.getMaxAllocHeap();
    memory["psram_total_bytes"] = ESP.getPsramSize();
    memory["psram_free_bytes"] = ESP.getFreePsram();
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
    bool available = get_current_climate(result);
    JsonObject climate = doc["climate"].to<JsonObject>();
    climate["available"] = result.available;
    if (available) {
        climate["sensor"] = result.sensor;
        climate["temperature"] = result.temperature;
        climate["humidity"] = result.humidity;
        climate["last_retrieved"] = result.last_retrieved;
    }
}


static void handle_status() {
    log_trace(TAG, "GET /api/status");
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
    parse_memory(doc);

    // Weather
    parse_weather(doc);

    // Climate
    parse_climate(doc);

    doc.shrinkToFit();
    send_json(doc);
}


static void handle_led() {
    log_verbose(TAG, "POST /api/led");

    JsonDocument request;
    DeserializationError error = 
        deserializeJson(request, get_web_server().arg("plain"));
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


static ClimateSample get_latest_climate_sample() {
    CurrentClimate climate {};
    get_current_climate(climate);
    ClimateSample sample {};
    sample.timestamp = climate.last_retrieved;
    sample.temperature = climate.temperature;
    sample.humidity = climate.humidity;
    return sample;
}


// if param not found, returns default_value
static bool get_limit_parameter(std::size_t& limit) {
    WebServer& server = get_web_server();
    if (! server.hasArg("limit")) {
        log_trace(TAG, "No limit parameter");
        return false;
    }

    long requested_limit {};
    if (!parse_positive_int(server.arg("limit"), requested_limit)) {
        handle_bad_request("Invalid limit parameter"); 
        return false;
    }

    limit = static_cast<std::size_t>(requested_limit);
    log_trace(TAG, "limit %d", limit);
    return true;
}


static void handle_climate_history() {
    log_trace(TAG, "GET /api/climate/history");

    JsonDocument doc;

    JsonObject meta = doc["meta"].to<JsonObject>();
    JsonArray climate_history = doc["climate_history"].to<JsonArray>();

    const std::size_t count = climate_history_size();
    std::size_t limit {};    
    if (! get_limit_parameter(limit)) {
        limit = count;
    }

    // Set the limit selection
    const std::size_t returned_count = std::min(count, limit);
    const std::size_t start = count - returned_count;

    // Meta data
    meta["available_samples"] = count;
    meta["returned_samples"] = returned_count;
    meta["capacity"] = climate_history_capacity();
    meta["sample_interval_sec"] = climate_sample_interval_ms() / 1000;

    // Climate data
    ClimateSample result {};
    for (std::size_t i = start; i < count ; i++) {
        if (get_climate_sample(i, result)) {
            JsonObject sample = climate_history.add<JsonObject>();
            sample["timestamp"] = result.timestamp;
            sample["temperature"] = round_to_2dp(result.temperature);
            sample["humidity"] = round_to_2dp(result.humidity);
        }
    }

    send_json(doc);
}


static void handle_climate_config() {
    log_trace(TAG, "GET /api/climate/config");

    JsonDocument doc;

    doc["capacity"] = climate_history_capacity();
    doc["sample_interval_sec"] = climate_sample_interval_ms() / 1000;

    send_json(doc);
}


static bool get_tag_parameter(String& tag) {
    WebServer& server = get_web_server();
    if (! server.hasArg("tag")) {
        log_debug(TAG, "No tag parameter");
        return false;
    }

    tag = server.arg("tag");
    log_debug(TAG, "Tag %s", tag.c_str());
    return true;
}


static void handle_get_loglevel() {
    log_trace(TAG, "GET /api/logging/level");
    JsonDocument doc;

    String tag {};
    if (! get_tag_parameter(tag)) {
        // no tag param
        doc["level"] = loglevel_to_string(get_log_level());
        send_json(doc);
        return;
    }

    // validate tag
    const char* tag_str = tag.c_str();
    if (! is_log_tag_valid(tag_str)) {
        handle_bad_request("Invalid tag parameter");
        return;
    }

    // all okay
    doc["tag"] = tag_str;
    doc["level"] = loglevel_to_string(get_log_level(tag_str));
    send_json(doc);
}


static void handle_set_loglevel() {
    log_trace(TAG, "POST /api/logging/level");

    // Params should have been sent as raw JSON (postman raw body)
    if (!get_web_server().hasArg("plain")) {
        handle_bad_request("No JSON to decode");
        return;
    }

    // Decode the JSON
    JsonDocument request;
    DeserializationError error = 
        deserializeJson(request, get_web_server().arg("plain"));
    if (error) {
        handle_bad_request("invalid JSON");
        return;
    }

    // Save the requested values, which may not be set
    const char* requested_tag   = request["tag"].as<const char*>();
    const char* requested_level = request["level"].as<const char*>();
    log_debug(TAG, 
        "Requested tag %s, level %s", 
        requested_tag ? requested_tag : "(default)",
        requested_level ? requested_level : "(missing)"
    );

    if (requested_level == nullptr) {
        handle_bad_request("Level parameter not given");
        return;
    }

    // validate level
    LogLevel level {};
    if (! string_to_loglevel(requested_level, level)) {
        handle_bad_request("Invalid level parameter");
        return;
    }

    // validate tag
    if (request["tag"].is<JsonVariant>()) {
    // if (request.containsKey("tag")) {
    // if (requested_tag != nullptr) {
        if (! is_log_tag_valid(requested_tag)) {
            handle_bad_request("Invalid tag parameter");
            return;
        }
    }

    // Start the response
    JsonDocument doc;
    doc["level"] = loglevel_to_string(level);
    
    // Change the level
    if (requested_tag != nullptr) {
        set_log_level(requested_tag, level);
        doc["tag"] = requested_tag;
    } else {
        set_log_level(level);
    }

    send_json(doc);
}


static void register_routes() {
    auto& server = get_web_server();

    server.on("/uptime", HTTP_GET, handle_uptime);
    server.on("/api/status", HTTP_GET, handle_status);
    server.on("/api/led", HTTP_POST, handle_led);
    // Climate APIs
    server.on("/api/climate/history", HTTP_GET, handle_climate_history);
    server.on("/api/climate/config", HTTP_GET, handle_climate_config);
    // Logging APIs
    server.on("/api/logging/level", HTTP_GET, handle_get_loglevel);
    server.on("/api/logging/level", HTTP_POST, handle_set_loglevel);

}


static bool setup_server() {
    if (! setup_web_server()) {
        return false;
    }

    // app-specific endpoints
    register_routes();
    start_web_server();
    return true;
}


static void setup_climate() {
    static ClimateSensorConfig climate_config {
        "aht20",
        sda_pin,
        scl_pin
    };
    climate_sensor_available = setup_climate_sensor(climate_config);
}


static void setup_sensors() {
    setup_climate();
}


static void setup_onboard_led() {
    pixel.begin();
    pixel.setBrightness(20);
    pixel.clear();
    pixel.show();
    led_state = false;
    set_pixel(led_state);
}


static void init_logging() {
    setup_logging(LogLevel::INFO);
    set_log_level("BoardStatus", LogLevel::VERBOSE);
    set_log_level("Climate",     LogLevel::TRACE);
    set_log_level("ClimateHistory", LogLevel::TRACE);
    set_log_level("Weather",     LogLevel::VERBOSE);
    set_log_level("WebServer",   LogLevel::VERBOSE);
    // set_log_level("WiFi",        LogLevel::INFO);
    set_log_level("Heartbeat",   LogLevel::NONE);
    log_debug(TAG, "Logging initialised");
}

static void setup_filesystem() {
    log_info(TAG, "Mounting file system");
    if (!LittleFS.begin(false)){
      log_error(TAG, "An Error has occurred while mounting LittleFS");
      return;
    }
}

void setup() {
    Serial.begin(115200);
    init_logging();
    setup_heartbeat();
    setup_filesystem();
    setup_climate_history();
    setup_wifi();
    setup_server();
    setup_sensors();
    setup_onboard_led();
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

    update_web_server();
}


void loop() {
    heartbeat();
    if (update_climate()) {
        record_climate_sample(get_latest_climate_sample());
        // print_climate_history();
    }
    handle_network_services();
}
