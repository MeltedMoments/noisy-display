// openweather.cpp

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "wifi_connection.h"
#include "openweather.h"
#include "time_service.h"
#include "caCert.h"
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "Weather";    // Logging

static constexpr const char* WEATHER_BASE_URL = "https://api.openweathermap.org/data/4.0/onecall/current";
static constexpr const char* WEATHER_ICON_URL = "https://openweathermap.org/payload/api/media/file";
static constexpr const char* UNITS = "metric";
static constexpr uint32_t MUTEX_TIMEOUT_MS = 100;

static bool weather_available = false;
static WeatherTaskConfig task_config = {};
static CurrentWeather current_weather = {};
static SemaphoreHandle_t weather_mutex = nullptr;

static bool parse_weather(const String& json, CurrentWeather& result) {
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, json);
    if (error) {
        log_error(TAG, "JSON parse error: %s", error.c_str());
        // Serial.printf("JSON parse error: %s\r\n", error.c_str());
        return false;
    }

    auto data = doc["data"][0];
    if (! doc["timezone"].is<const char*>() ||
        ! data["temp"].is<double>() ||
        ! data["feels_like"].is<double>()) {
        log_error(TAG, "Missing or invalid weather data");
        // Serial.println("Missing or invalid weather data");
        return false;
    }    

    const char* timezone = doc["timezone"].as<const char*>();
    double temperature = data["temp"].as<double>();
    double feels_like = data["feels_like"].as<double>();
    const char* weather = data["weather"][0]["main"] | "";
    const char* description = data["weather"][0]["description"] | "";
    const char* icon = data["weather"][0]["icon"] | "";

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

std::string build_weather_url(double latitude, double longitude, const char* api_key) {
    char url[256];

    int len = snprintf(
        url,
        sizeof(url),
        "%s?lat=%f&lon=%f&units=%s&appid=%s",
        WEATHER_BASE_URL,
        latitude,
        longitude,
        UNITS,
        api_key
    );

    if (len = 0 || len >= sizeof(url)) {
        log_error(TAG, "Building URL failed: length %d", len);
        // Serial.printf("Building URL failed: length %d\r\n", len);
        return nullptr;
    }
    return url;
}

std::string build_weather_icon_url(const char* icon) {
    char url[256];

    int len = snprintf(
        url,
        sizeof(url),
        "%s/%s.png",
        WEATHER_ICON_URL,
        icon
    );

    if (len = 0 || len >= sizeof(url)) {
        log_error(TAG, "Building URL failed: length %d", len);
        return nullptr;
        // Serial.printf("Building URL failed: length %d\r\n", len);
    }
    return url;
}

static String retrieve_weather(const char* url) {
    String body = "";

    WiFiClientSecure client;
    client.setCACert(OPENWEATHER_ROOT_CA);
// client.setInsecure();

    HTTPClient http;

    http.setConnectTimeout(3000);
    http.setTimeout(5000);    

    // parse the URL
    bool success = http.begin(client, url);
    if (! success) {
        log_error(TAG, "HTTPS parsing error url: %s", url);
        // Serial.printf("HTTPS parsing error url: %s\r\n", url);
        return body;
    }

    // perform the (blocking) request
    time_t now = time(nullptr);
    // Serial.printf("Current time: %s", ctime(&now));    
    log_trace(TAG, "Current time: %s", ctime(&now));    

    int status = http.GET();
    log_trace(TAG, "HTTP status: %d", status);
    // Serial.printf("HTTP status: %d\r\n", status);

    if (status == HTTP_CODE_OK) {
        body = http.getString();
    } else if (status > 0) {
        log_error(TAG, "HTTP error: %d", status);
        // Serial.printf("HTTP error: %d\r\n", status);
    } else {
        log_error(TAG, "Request failed: %s",
            http.errorToString(status).c_str());
        // Serial.printf("Request failed: %s\r\n",
        //             http.errorToString(status).c_str());
    }
    http.end();

    return body;
}

static bool set_current_weather(const CurrentWeather& result) {
    if (xSemaphoreTake(weather_mutex, pdMS_TO_TICKS(MUTEX_TIMEOUT_MS))) {
        current_weather = result;
        weather_available = true;
        xSemaphoreGive(weather_mutex);
        return true;
    }
    return false;
}

bool get_current_weather(CurrentWeather& result) {
    if (weather_mutex == nullptr) {
        return false;
    }

    if (xSemaphoreTake(weather_mutex, pdMS_TO_TICKS(MUTEX_TIMEOUT_MS)) != pdTRUE) {
        return false;
    }

    const bool available = weather_available;

    if (available) {
        result = current_weather;
    }
    
    xSemaphoreGive(weather_mutex);
    return available;
}

static void show_stackspace() {
    // Get the minimum remaining stack space of the current task (unit: byte)
    UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    log_info(TAG,"Minimum remaining stack for weather task: %u", uxHighWaterMark);
    // Serial.printf("Minimum remaining stack for weather task: %u \r\n", uxHighWaterMark);
}


static void weather_task (void *pvParameters) {
    // Retrieve the weather parameters
    const auto& config = 
        *static_cast<const WeatherTaskConfig*>(pvParameters);
        
    for (;;) {
        if ( !is_network_ready() || !is_time_valid()) {
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        // if (! is_time_valid()) {
        //     vTaskDelay(pdMS_TO_TICKS(500));
        //     continue;
        // }
        // Don't show full url as it contains the api-key
        log_debug(TAG, "Request URL: %s", WEATHER_BASE_URL);
        // Serial.printf("Request URL: %s\r\n", WEATHER_BASE_URL);
        String weather_json = retrieve_weather(config.url.c_str());

        CurrentWeather retrieved = {};
        if (weather_json.length() > 0 && parse_weather(weather_json, retrieved)) {
            retrieved.last_retrieved = 
                is_time_valid() ? time(nullptr) : 0;
            set_current_weather(retrieved);
            show_stackspace();
        }
        
        vTaskDelay(pdMS_TO_TICKS(config.interval_ms));
    }
}

void setup_weather(const WeatherTaskConfig& weather_config) {
    weather_mutex = xSemaphoreCreateMutex();
    if (weather_mutex == nullptr) {
        log_error(TAG, "Failed to create mutex"); 
        // Serial.println("Failed to create mutex"); 
        return;
    }

    task_config = weather_config;

    BaseType_t result = xTaskCreate(
        weather_task, 
        "Weather", 
        6144, 
        &task_config, 
        1, 
        nullptr
    );

    if (result != pdPASS) {
        log_error(TAG, "Failed to create weather task"); 
        // Serial.println("Failed to create weather task");
        vSemaphoreDelete(weather_mutex);
        weather_mutex = nullptr;
        return;
    }
}
