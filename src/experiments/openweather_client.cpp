// openweather_client.cpp

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include "HTTPClient.h"
#include "secrets.h"
#include "heartbeat.h"
#include "wifi_connection.h"
#include "openweather.h"

// constexpr unsigned long OPENWEATHER_REQUEST_INTERVAL_MS = 10 * 1000;
// constexpr const char* BASE_URL = "http://api.openweathermap.org/data/4.0/onecall/current";
// constexpr const char* UNITS = "metric";
// constexpr float AMSTERDAM_LATITUDE = 52.37;
// constexpr float AMSTERDAM_LONGITUDE = 4.9;

// constexpr uint32_t MUTEX_TIMEOUT_MS = 100;

// struct WeatherTaskConfig {
//     std::string url;
//     uint32_t interval_ms;
// };

// struct CurrentWeather {
//     std::string location;
//     double temperature;
//     double feels_like;
//     std::string weather;
//     std::string description;
//     std::string icon;
// };

static bool first_update = true;
static uint32_t last_request_time = 0;
// static CurrentWeather current_weather = {};
// static SemaphoreHandle_t weather_mutex = nullptr;

static bool parse_weather(const String& json, CurrentWeather& result) {
    JsonDocument doc;
    // CurrentWeather weather_data = {};

    DeserializationError error = deserializeJson(doc, json);
    if (error) {
        Serial.printf("JSON parse error: %s\r\n", error.c_str());
        return false;
    }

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

    Serial.printf("location: %s\r\n", timezone);
    Serial.printf("temperature: %.2f\r\n", temperature);
    Serial.printf("feels like: %.2f\r\n", feels_like);
    Serial.printf("weather main: %s\r\n", weather);
    Serial.printf("weather description: %s\r\n", description);
    Serial.printf("weather icon: %s\r\n", icon);
}

// static std::string build_weather_url(float latitude, float longitude, const char* api_key) {
//     char url[256];

//     int len = snprintf(
//         url,
//         sizeof(url),
//         "%s?lat=%f&lon=%f&units=%s&appid=%s",
//         BASE_URL,
//         latitude,
//         longitude,
//         UNITS,
//         api_key
//     );

//     if (len = 0 || len >= sizeof(url)) {
//         Serial.printf("Building URL failed: length %d\r\n", len);
//     }
//     return url;
// }

// static String retrieve_weather(const char* url) {
//     String body = "";
//     HTTPClient http;

//     http.setConnectTimeout(3000);
//     http.setTimeout(5000);    

//     // parse the URL
//     bool success = http.begin(url);
//     if (! success) {
//         Serial.printf("HTTP parsing error url: %s\r\n", url);
//         return body;
//     }

//     // perform the (blocking) request
//     int status = http.GET();
//     Serial.printf("HTTP status: %d\r\n", status);

//     if (status == HTTP_CODE_OK) {
//         body = http.getString();
//     } else if (status > 0) {
//         Serial.printf("HTTP error: %d\r\n", status);
//     } else {
//         Serial.printf("Request failed: %s\r\n",
//                     http.errorToString(status).c_str());
//     }
//     http.end();

//     return body;
// }

static void show_stackspace() {
    // Get the minimum remaining stack space of the current task (unit: byte)
    UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    Serial.printf("Minimum remaining stack for Task: %u \r\n", uxHighWaterMark);
}

// static bool set_current_weather(const CurrentWeather& weather) {
//     if (xSemaphoreTake(weather_mutex, pdMS_TO_TICKS(MUTEX_TIMEOUT_MS))) {
//         current_weather = weather;
//         xSemaphoreGive(weather_mutex);
//         return true;
//     }
//     return false;
// }

// bool get_current_weather(CurrentWeather& weather) {
//     if (xSemaphoreTake(weather_mutex, pdMS_TO_TICKS(MUTEX_TIMEOUT_MS))) {
//         weather = current_weather;
//         xSemaphoreGive(weather_mutex);
//         return true;
//     }
//     return false;
// }

static void print_current_weather() {
    CurrentWeather weather = {};
    get_current_weather(weather); 
    Serial.printf("location: %s\r\n", weather.location.c_str());
    Serial.printf("temperature: %.2f\r\n", weather.temperature);
    Serial.printf("feels like: %.2f\r\n", weather.feels_like);
    Serial.printf("weather main: %s\r\n", weather.weather.c_str());
    Serial.printf("weather description: %s\r\n", weather.description.c_str());
    Serial.printf("weather icon: %s\r\n", weather.icon.c_str());
}


// static void weather_task (void *pvParameters) {
//     // Retrieve the weather parameters
//     const auto& config = 
//         *static_cast<const WeatherTaskConfig*>(pvParameters);
        
//     for (;;) {
//         if (! is_network_ready()) {
//             vTaskDelay(pdMS_TO_TICKS(500));
//             continue;
//         }

//         Serial.printf("Request URL: %s\r\n", BASE_URL);
//         String weather_json = retrieve_weather(config.url.c_str());

//         CurrentWeather retrieved = {};
//         if (weather_json.length() > 0 && parse_weather(weather_json, retrieved)) {
//             set_current_weather(retrieved);
//             // if (xSemaphoreTake(weather_mutex, pdMS_TO_TICKS(MUTEX_TIMEOUT_MS))) {
//             //     current_weather = retrieved;
//             //     xSemaphoreGive(weather_mutex);
//             // }
//         }
//         print_current_weather();
//         show_stackspace();
        
//         vTaskDelay(pdMS_TO_TICKS(config.interval_ms));
//     }
// }

// // Create a separate FreeRTOS task for the weather request
// static void setup_weather_task() {
//     static WeatherTaskConfig weather_config {
//         build_weather_url(
//             AMSTERDAM_LATITUDE, 
//             AMSTERDAM_LONGITUDE, 
//             OPENWEATHER_API_KEY
//         ),
//         OPENWEATHER_REQUEST_INTERVAL_MS
//     };

//     weather_mutex = xSemaphoreCreateMutex();
//     if (weather_mutex == nullptr) {
//         Serial.println("Failed to create mutex"); 
//         return;
//     }

//     BaseType_t result = xTaskCreate(
//         weather_task, 
//         "Weather", 
//         4096, 
//         &weather_config, 
//         1, 
//         nullptr
//     );
//     if (result != pdPASS) {
//         Serial.println("Failed to create weather task");
//         return;
//     }
// }

void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    setup_wifi();
    setup_weather();
}

static void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}
    
static bool retrieve_weather() {
    unsigned long now = millis();
    if (now - last_request_time < 3000) {
        return false;
    }

    last_request_time = now;
    print_current_weather();
    return true;
}


void loop() {
    heartbeat();
    retrieve_weather();
}