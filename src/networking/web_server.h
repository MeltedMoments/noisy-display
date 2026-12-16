// web_server.h
#pragma once

#include <WebServer.h>
#include <ArduinoJson.h>

bool setup_web_server();
WebServer& get_web_server();
void start_web_server();
void update_web_server();
void handle_bad_request(String msg);
void send_json(JsonDocument doc);

bool parse_positive_int(const String& input, long& result);
