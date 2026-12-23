// web_server.cpp

#include <cstdlib>
#include <cerrno>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <LittleFS.h>
#include "utilities/logger_esp32.h"

static constexpr char TAG[] = "WebServer";    // Logging
static WebServer server(80);


WebServer& get_web_server() {
    return server;
}


bool parse_positive_int(const String& input, long& result) {
    const char* start = input.c_str();
    char* end = nullptr;

    // strtol() returns where parsing stopping in end
    errno = 0;
    const long value = std::strtol(start, &end, 10);        // base 10

    if (start == end) {
        // no number found
        return false;      
    }

    if (*end != '\0') {
        // parsing incomplete, bad string (not an int)
        return false;
    }

    if (errno == ERANGE || value <=0) {
        // bad value
        return false;
    }

    result = value;
    return true;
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


static void handle_root() {
    log_verbose(TAG, "GET /");
    // Serial.println("GET /");
    File file = LittleFS.open("/index.html", "r");
    if (! file) {
        server.send(404, "text/plain", "index.html not found");
        return;
    }
    server.streamFile(file, "text/html");
    file.close();
}


bool setup_web_server() {
    if (! LittleFS.begin(false)) {
        log_error(TAG, "LittleFS mount failed");
        // Serial.println("LittleFS mount failed");
        return false;
    }
    return true;
}


void start_web_server() {
    server.on("/", HTTP_GET, handle_root);
    server.onNotFound(handle_not_found);
    server.serveStatic("/", LittleFS, "/");

    server.begin();
    log_info(TAG, "Web server started");
    // Serial.println("Web server started");
}


void update_web_server() {
    server.handleClient();
}


void send_json(JsonDocument doc) {
    String json;
    serializeJsonPretty(doc, json);

    server.send(200, "application/json", json);
}
