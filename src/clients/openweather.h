// openweather.h
#pragma once

#include <string>

struct WeatherTaskConfig {
    std::string url;
    uint32_t interval_ms;
};

struct CurrentWeather {
    std::string timezone;
    double temperature;
    double feels_like;
    std::string condition;
    std::string description;
    std::string icon;
    time_t last_retrieved;
};

std::string build_weather_url(double latitude, double longitude, const char* api_key);
std::string build_weather_icon_url(const char* icon);
bool get_current_weather(CurrentWeather& result);
void setup_weather(const WeatherTaskConfig& config);