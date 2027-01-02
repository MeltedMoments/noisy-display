# Backlog

## BoardStatus/NoisyDisplay

### Stage 1 — BoardStatus foundation Complete
Web server/client, dashboard, LittleFS, weather, climate, time service, integration tests and architectural extraction.

### Stage 1A - Data logging
Circular buffer, RAM/PSRAM allocation, persistent csv logging (littleFS), file rotation, historical data API, data graphs

### Stage 2 — Reliable networking

Multiple known networks, HTTPS client, connection loss, reconnection and network service recovery.

Goal: a board that can recover without human intervention.



### Stage 3 — Reliability testing

Mock weather server, controlled failures, heap monitoring, sensor failures and extended operation.

Goal: confidence in unattended operation.



### Stage 4 — ESP-NOW

Board-to-board communication, coexistence with Wi-Fi, message delivery and recovery.

Goal: establish the feasibility of a separate sensor and display for Noisy.



### Stage 5 — Return to NoisyDisplay

Integrate proven services, deployment procedures and application-specific status information.

Goal: a genuinely usable NoisyDisplay installation.



###  Stage 6 — Secure remote monitoring

Authentication, authorisation, network isolation, VPN access and secure deployment.

Goal: establish the foundations for Watermill.

### Priorities

| Priority | Area         | Experiment                                        |
| -------- | ------------ | ------------------------------------------------- |
| High     | Networking   | HTTPS client with certificate validation          |
| High     | Networking   | Multiple known Wi-Fi networks                     |
| High     | Testing      | Wi-Fi failure and recovery                        |
| High     | Testing      | Mock weather server                               |
| High     | Testing      | Failure injection and recovery                    |
| High     | Testing      | Long-running stability and heap monitoring        |
| Medium   | Deployment   | Firmware and LittleFS update workflow             |
| Medium   | Security     | Request limits and defensive validation           |
| Medium   | Hardware     | Sensor rediscovery and recovery                   |
| Medium   | Networking   | ESP-NOW communication                             |
| Medium   | NoisyDisplay | Integrate reusable networking and status services |
| Low      | Architecture | Colocate `.cpp` and `.h` files                    |
| Low      | Weather      | Wind speed, Beaufort scale and direction          |
| Deferred | Networking   | HTTPS server                                      |
| Deferred | Security     | Authentication and authorisation                  |
| Deferred | Security     | Network isolation and VPN access                  |


### Comprehensive (?) list
|   | Area         | Future experiment                                 |
| --| ------------ | ------------------------------------------------- |
|✅ | Architecture | Extract BoardStatus into a standalone application |
|   | Architecture | Colocate .cpp and .h files                       |
|   | Testing      | Mock weather server                               |
|   | Testing      | Failure injection and recovery                    |
|   | Testing      | Long-running stability and heap monitoring        |
|   | Networking   | Multiple known Wi-Fi networks                     |
|   | Networking   | HTTPS client with certificate validation          |
|   | Networking   | HTTPS server                                      |
|   | Networking   | ESP-NOW communication                             |
|   | Networking   | MQTT                                              |
|   | Security     | Authentication and authorisation                  |
|   | Security     | Request limits and defensive validation           |
|   | Security     | Network isolation and VPN access                  |
|   | Hardware     | Sensor rediscovery and recovery                   |
|   | Deployment   | Firmware and LittleFS update workflow             |
|   | NoisyDisplay | Integrate reusable networking and status services |
|   | WiFi         | Boot with the access point unavailable.           |
|   | WiFi         | Access point becomes available after boot.        |
|   | WiFi         | Connection lost during normal operation.          |
|   | WiFi         | Automatic reconnection.                           |
|   | WiFi         | Repeated connection losses.                       |
|   | WiFi         | Web server and mDNS availability after reconnection.|           
|   | WiFi         | Continued sensor measurements while disconnected. |      
|   | Weather      | Display windspeed (beaufort) and direction (icon?)|   
|✅ | Logging      | Implement a logging system, with debug levels     |   
|✅ | Logging      | Change debug level via API                        |   
|   | Logging      | Persistent logfile                                |   
|   | Logging      | Test truncated messages                           |   
|✅ | Climate graphs| Fix tooltips (time not timestamp)                |   
|   | Climate graphs| Fix x-axis time labels                           |   

#### Logging extras
- Persistent logging configuration using Preferences.
- A BoardStatus API for viewing and changing log levels.
- A logging configuration panel on the web page.
- Persistent, rotating log files.
- Remote logging via MQTT.   



| Area         | Future experiment                      |
| ------------ | -------------------------------------- |
| Data logging | Fixed-size circular measurement buffer |
| Data logging | RAM and PSRAM allocation               |
| Data logging | Persistent CSV logging to LittleFS     |
| Data logging | File rotation and retention policy     |
| Data logging | Historical data retrieval API          |
| Data logging | Power-loss and storage-full recovery   |
| Frontend     | Historical measurement graphs          |
| Testing      | Circular buffer and logging unit tests |


## Roadmap http, storage, logging, mqtt

| Milestone                            | Status                |
| ------------------------------------ | --------------------- |
| HTTP server and client               | Done                  |
| Climate history and circular buffer  | Done                  |
| Live graphs                          | Done                  |
| JavaScript modularisation            | Done                  |
| Partition inspection                 | Done                  |
| NVS / Preferences                    | Basic experiment done |
| LittleFS experiments                 | Next                  |
| Persistent climate history           | Planned               |
| Structured logging                   | Planned               |
| Persistent and rotating logs         | Planned               |
| MQTT experiments                     | Planned               |
| MQTT integration                     | Planned               |
| Multi-device communication           | Planned               |
| Remote logging                       | Planned               |
| OpenHAB integration                  | Future                |
| Network failure and recovery testing | Future                |
| OTA firmware updates                 | Future                |
| Performance instrumentation          | Future                |