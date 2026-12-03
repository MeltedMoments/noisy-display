// openweather_client.cpp

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include "HTTPClient.h"
#include "heartbeat.h"
#include "secrets.h"
#include "wifi_connection.h"
#include "openweather.h"
#include "time_service.h"

constexpr unsigned long OPENWEATHER_REQUEST_INTERVAL_MS = 15 * 1000;
constexpr float AMSTERDAM_LATITUDE = 52.37;
constexpr float AMSTERDAM_LONGITUDE = 4.9;
// See https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv#L318
constexpr char LOCAL_TIMEZONE[] = "CET-1CEST,M3.5.0,M10.5.0/3";

static bool first_update = true;
static uint32_t last_request_time = 0;

static bool parse_weather(const String& json, CurrentWeather& result) {
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, json);
    if (error) {
        Serial.printf("JSON parse error: %s\r\n", error.c_str());
        return false;
    }

    // Check that we have valid data

    const char* timezone = doc["timezone"].as<const char*>();
    auto data = doc["data"][0];
    double temperature = data["temp"].as<double>();
    double feels_like = data["feels_like"].as<double>();
    const char* weather = data["weather"][0]["main"].as<const char*>();
    const char* description = data["weather"][0]["description"].as<const char*>();
    const char* icon = data["weather"][0]["icon"].as<const char*>();

    result = {
        timezone,
        temperature,
        feels_like,
        weather,
        description,
        icon
    };
    return true;
}

static void print_json(const String& json) {
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, json);
    if (error) {
        Serial.printf("JSON parse error: %s\r\n", error.c_str());
        return;
    }
    const char* timezone = doc["timezone"].as<const char*>();
    auto data = doc["data"][0];
    float temperature = data["temp"].as<float>();
    float feels_like = data["feels_like"].as<float>();
    const char* weather = data["weather"][0]["main"].as<const char*>();
    const char* description = data["weather"][0]["description"].as<const char*>();
    const char* icon = data["weather"][0]["icon"].as<const char*>();

    Serial.printf("timezone: %s\r\n", timezone);
    Serial.printf("temperature: %.2f\r\n", temperature);
    Serial.printf("feels like: %.2f\r\n", feels_like);
    Serial.printf("weather main: %s\r\n", weather);
    Serial.printf("weather description: %s\r\n", description);
    Serial.printf("weather icon: %s\r\n", icon);
}

static void show_stackspace() {
    // Get the minimum remaining stack space of the current task (unit: byte)
    UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    Serial.printf("Minimum remaining stack for Task: %u \r\n", uxHighWaterMark);
}

static void print_current_weather() {
    CurrentWeather weather = {};
    const bool available = get_current_weather(weather); 

    if (! available) {
        Serial.println("Weather data not available");
        return;
    }
    Serial.printf("timezone: %s\r\n", weather.timezone.c_str());
    Serial.printf("temperature: %.2f\r\n", weather.temperature);
    Serial.printf("feels like: %.2f\r\n", weather.feels_like);
    Serial.printf("weather main: %s\r\n", weather.weather.c_str());
    Serial.printf("weather description: %s\r\n", weather.description.c_str());
    Serial.printf("weather icon: %s\r\n", weather.icon.c_str());
    uint32_t last_retrieved = weather.last_retrieved;
    Serial.printf("last retrieved: %s\r\n", 
        last_retrieved == 0 ? "" : format_time(last_retrieved).c_str());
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
    
void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    setup_wifi();
    setup_time(LOCAL_TIMEZONE);
    setup_weather_retrieval();
}

static void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}
    
static bool retrieve_weather() {
    unsigned long now = millis();
    if (now - last_request_time < 5000) {
        return false;
    }

    last_request_time = now;
    print_current_weather();
    show_stackspace();
    return true;
}

void loop() {
    heartbeat();
    retrieve_weather();
}