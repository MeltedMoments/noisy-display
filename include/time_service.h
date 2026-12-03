// time_service.h
#pragma once

void setup_time();
bool is_time_valid();
std::string format_time(time_t the_time, const char* format="%Y-%m-%d %H:%M:%S");
