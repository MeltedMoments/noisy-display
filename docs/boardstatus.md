# BoardStatus — Technical overview

## 1. Purpose

BoardStatus is an ESP32-based monitoring utility developed as part of the Noisy project experiments.

It provides a browser-based dashboard and a JSON API for monitoring board status, network connectivity, external weather information and optional local climate measurements.

The longer-term intention is to identify reusable components and services for other embedded applications, including NoisyDisplay and Watermill.

## 2. Current functionality

- Wi-Fi connectivity and automatic reconnection.
- mDNS hostname resolution.
- HTTP web server and JSON API.
- Remote control of the on-board LED.
- Periodic retrieval of OpenWeather data.
- Optional AHT20 temperature and humidity sensor.
- NTP time synchronisation.
- Responsive browser-based status dashboard.
- External Python integration test suite.

## 3. Architecture

### Network services

Wi-Fi connectivity is managed using event-driven callbacks. Network-dependent services are started once connectivity has been established.

The ESP32 operates as both an HTTP server and an HTTP client.

### Web server

The web server provides the following endpoints:

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/` | Status dashboard |
| GET | `/api/status` | Current board and measurement data |
| POST | `/api/led` | Set the on-board LED state |
| GET | `/uptime` | Board uptime |

HTML, CSS and JavaScript resources are stored in the LittleFS filesystem, independently of the application firmware.

### Weather service

External weather information is retrieved periodically from OpenWeather.

Retrieval takes place in a separate FreeRTOS task to avoid blocking the main application loop during external HTTP requests.

The latest successful weather reading is cached and protected by a mutex. Failed retrievals do not overwrite previously valid data.

### Climate service

Local temperature and relative humidity are measured using an optional AHT20 sensor connected via I2C.

The sensor is initialised at startup. Failure to initialise the sensor does not prevent the application from operating.

Climate measurements are retrieved periodically, currently at 15-second intervals, independently of dashboard requests.

The climate service separates measurement acquisition from access to the cached measurement:

- `setup_climate_sensor()` — initialise the sensor.
- `is_climate_ready()` — report sensor readiness.
- `update_climate()` — perform periodic measurement acquisition.
- `get_current_climate()` — retrieve the latest successful measurement.

Sensor readiness and measurement availability are treated as separate states. Failed measurements do not overwrite previously valid readings.

### Time service

The board synchronises its clock using NTP.

Measurement retrieval times are represented as Unix timestamps. When the board clock is not yet valid, the retrieval timestamp is represented as `null` in the API.

Timestamp formatting is the responsibility of the frontend.

## 4. Status API

The `/api/status` response is organised into logical sections.

| Section | Contents |
|---|---|
| `board` | Board identity, uptime and LED state |
| `wifi` | Connectivity, SSID, IP address, RSSI and reconnection configuration |
| `memory` | Flash memory information |
| `weather` | Latest external weather information |
| `climate` | Local temperature and humidity information |

Weather information may be `null` before the first successful retrieval.

The climate section includes an explicit `available` flag. When a measurement is available, the section includes:

- Sensor identifier.
- Temperature in degrees Celsius.
- Relative humidity as a percentage.
- Timestamp of the last successful retrieval.

## 5. Frontend

The dashboard is implemented using HTML, CSS and vanilla JavaScript, without a frontend framework.

The CSS architecture follows CUBE CSS principles:

- **Composition:** reusable layout patterns, including stack, spread, cluster and columns.
- **Utility:** typography, spacing and other single-purpose styling.
- **Block:** cards, buttons, switches and status indicators.
- **Exception:** conditional appearance and layout.

The dashboard supports automatic and manual refresh, remote LED control and responsive layouts for desktop and mobile devices.

The climate card is displayed only when climate measurements are available. When the climate card is hidden, the weather card spans the full dashboard width.

The frontend can be developed independently of the ESP32 using a local HTTP server and a captured status JSON response. (Note, if port changes, then change status.js too (or change test to 'localhost' not the port)).

```
### html, js and css files in <project>/data
$ cd ~/<project>
$ python3 -m http.server 8000 --directory data
### then browse to localhost:8000
```

## 6. Integration testing

Integration tests are implemented in Python using pytest and requests.

Tests communicate with a running ESP32 application through its HTTP interface.

| Test module | Coverage |
|---|---|
| `test_status.py` | Status API structure, data types and board information |
| `test_led.py` | LED control and request validation |
| `test_weather.py` | Weather data, availability and timestamps |
| `test_web_resources.py` | Static resources, MIME types, content and missing resources |
| `test_responsiveness.py` | Repeated requests and basic responsiveness |
| `test_climate.py` | Sensor availability, measurement validity, timestamps and periodic retrieval |

The expected climate sensor availability is explicitly configured using the `--climate present` or `--climate absent` command-line option.

The full integration test suite has passed on Swift using its IPv4 address. Climate tests pass or skip as appropriate for the configured sensor availability.

## 7. Known limitations

- Wokwi filesystem image updates are currently unreliable.
- External weather requests currently use HTTP rather than HTTPS.
- The web server does not yet provide authentication or HTTPS.
- Climate measurement acquisition is synchronous.
- Climate sensor detection takes place at startup only.
- Automated failure injection and recovery testing have not yet been implemented.
- Previously successful measurements may be retained following retrieval failures, without an explicit stale-data indicator.

## 8. Future work

- Extract BoardStatus into a standalone utility and identify reusable services.
- Support multiple known Wi-Fi networks.
- Implement and test secure HTTP client communication.
- Investigate HTTPS server support and authentication.
- Introduce a mock weather server for deterministic integration testing.
- Extend connectivity, sensor failure and recovery tests.
- Investigate long-running stability and memory usage.
- Improve firmware and LittleFS deployment procedures.
- Experiment with ESP-NOW communication.
- Investigate additional climate sensors and derived measurements.
- Integrate relevant services into NoisyDisplay and Watermill.