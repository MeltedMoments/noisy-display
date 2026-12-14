// web_server.cpp

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <LittleFS.h>

static WebServer server(80);


WebServer& get_web_server() {
    return server;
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
    Serial.println("GET /");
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
        Serial.println("LittleFS mount failed");
        return false;
    }
    return true;
}


void start_web_server() {
    server.on("/", HTTP_GET, handle_root);
    server.onNotFound(handle_not_found);
    server.serveStatic("/", LittleFS, "/");

    server.begin();
    Serial.println("Web server started");
}


void update_web_server() {
    server.handleClient();
}


void send_json(JsonDocument doc) {
    String json;
    serializeJsonPretty(doc, json);

    server.send(200, "application/json", json);
}
