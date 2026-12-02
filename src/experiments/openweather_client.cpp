// openweather_client.cpp

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "HTTPClient.h"
#include "secrets.h"
#include "heartbeat.h"
#include "wifi_connection.h"

constexpr unsigned long OPENWEATHER_REQUEST_INTERVAL_MS = 10 * 1000;
constexpr const char* BASE_URL = "http://api.openweathermap.org/data/4.0/onecall/current";
constexpr const char* UNITS = "metric";
constexpr float AMSTERDAM_LATITUDE = 52.37;
constexpr float AMSTERDAM_LONGITUDE = 4.9;

WiFiClientSecure client;
HTTPClient http;
bool first_update = true;
unsigned long last_request_time = 0;

void display_json(const String& json) {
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

std::string build_weather_url(float latitude, float longitude, const char* api_key) {
    char url[256];

    int len = snprintf(
        url,
        sizeof(url),
        "%s?lat=%f&lon=%f&units=%s&appid=%s",
        BASE_URL,
        latitude,
        longitude,
        UNITS,
        api_key
    );

    if (len = 0 || len >= sizeof(url)) {
        Serial.printf("Building URL failed: length %d\r\n", len);
    }
    return url;
}

String retrieve_weather(const char* url) {
    String body = "";
    // parse the URL
    bool success = http.begin(url);
    if (! success) {
        Serial.printf("HTTP parsing error url: %s\n", url);
        return body;
    }

    // perform the (blocking) request
    int status = http.GET();
    Serial.printf("HTTP status: %d\r\n", status);

    if (status == HTTP_CODE_OK) {
        body = http.getString();
    } else if (status > 0) {
        Serial.printf("HTTP error: %d\n", status);
    } else {
        Serial.printf("Request failed: %s\n",
                    http.errorToString(status).c_str());
    }
    //     if (status > 0) {
    //     body = http.getString();
    // } else {
    //     Serial.printf("Request failed: %s\n", http.errorToString(status).c_str());
    // }
    http.end();

    return body;
}

void heartbeat() {
    if (update_heartbeat()) {
        Serial.println("Heartbeat");
    }
}

void weather_task (void *pvParameters) {
    std::string url = build_weather_url(
        AMSTERDAM_LATITUDE, AMSTERDAM_LONGITUDE, OPENWEATHER_API_KEY);

    for (;;) {
        if (! is_network_ready()) {
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

    Serial.printf("Request URL: %s\r\n", BASE_URL);
    auto weather = retrieve_weather(url.c_str());
    display_json(weather);
    vTaskDelay(pdMS_TO_TICKS(OPENWEATHER_REQUEST_INTERVAL_MS));
        // }
    }
}

void setup() {
    Serial.begin(115200);
    setup_heartbeat();
    setup_wifi();
    xTaskCreate(weather_task, "Hello", 4096, NULL, 1, NULL);
}

void loop() {
    heartbeat();
}



// void handle_weather_update() {
//     if (! is_network_ready()) {
//         return;
//     }
//     unsigned long now = millis();
//     if (first_update ||
//         now - last_request_time >= OPENWEATHER_REQUEST_INTERVAL_MS) {
//         first_update = false;
//         String weather = retrieve_weather(
//             AMSTERDAM_LATITUDE, AMSTERDAM_LONGITUDE, OPENWEATHER_API_KEY);
//         display_json(weather);
//         last_request_time = millis();
//     }
// }

// String retrieve_weather(float latitude, float longitude, const char* api_key) {
//     std::string url = build_weather_url(latitude, longitude, api_key);
//     // Serial.printf("Request URL: %s\r\n", url.c_str());
//     http.begin(url.c_str());
//     int status = http.GET();

//     Serial.printf("HTTP status: %d\r\n", status);

//     String body = "";
//     if (status > 0) {
//         body = http.getString();
//     } else {
//         Serial.printf("Request failed: %s\n", http.errorToString(status).c_str());
//     }
//     http.end();

//     return body;
// }

