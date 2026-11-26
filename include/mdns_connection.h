// mdns_connection.h
#pragma once

// #include <Arduino.h>
// // #include <ArduinoJson.h>
// #include <WiFi.h>
// #include <WebServer.h>
// #include <ESPmDNS.h>
// #include "wifi_config.h"
// #include "wifi_connection.h"

// // WebServer server(80);

// static const char *html_page = R"raw(
// <!DOCTYPE html>
// <html>
// <head>
//     <title>ESP-IDF: ESP32 Web Server</title>
//     <meta name="viewport" content="width=device-width, initial-scale=1">
// </head>
// <body>
//     <h1>ESP-IDF: ESP32 Web Server</h1>
//     <p>Hello from ESP32!</p>
// </body>
// </html>
// )raw";

bool setup_mdns(const char* board_name);
//  {
//     if (!MDNS.begin(board_name)) {
//         Serial.println("Error setting up mDNS responder!");
//         return false;
//     }
//     Serial.println("mDNS responder started");

//     // // Start tcp (http) server
//     // server.begin();
//     // Serial.println("TCP server started");

//     // Add service to MDNS-SD
//     MDNS.addService("http", "tcp", 80);
//     Serial.println("mDNS service added");

//     return true;
// }

