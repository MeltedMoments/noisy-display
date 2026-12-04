# Test Matrices

## Noise Level calculation [20260919]

### Boundary checks

| **ID** | ☑️ |U/I  | Phase | **Scenario**                        | **Setup**    | **Expected** |
| -----  | -- | --- | ----- | ----------------------------------- | ------------ | -------------|
| CFG-01 | ✅ | U   | defaults   | Defaults create valid config      | MigToolConfig::defaults()                    | preflight, staging→local, dry-run true, writes false |

| ☑️ | **raw dB** | **current** | **expected** | **reason**                            |
| -- | ---------- | ----------- | ------------ | ------------------------------------- |
| ✅ | MIN_DB-10  | 0           | 0            | below MIN_DB clamps to minimum        |
| ✅ | MIN_DB     | 0           | 0            | exactly minimum                       |
| ✅ | MIN_DB+1   | 0           | 0            | remains level 0                       |
| ✅ | MAX+DB     | 0           | 8            | maximum                               |
| ✅ | MAX_DB+10  | 0           | 8            | above maximum clamps to maximum       |

### Hysteresis 
| ☑️ | **raw dB** | **current** | **expected** | **reason**                            |
| -- | ---------- | ----------- | ------------ | ------------------------------------- |
| ✅ | 57         | 2           | 0            |                                     |
| ✅ | 59.4       | 2           | 1            | just below lower threshold          |
| ✅ | 59.5       | 2           | 2            | exactly threshold: hold             |
| ✅ | 59.6       | 2           | 2            | just inside hysteresis              |
| ✅ | 59         | 0           | 0            |                                     |
| ✅ | 64         | 2           | 2            |                                     |
| ✅ | 67         | 2           | 2            |                                     |
| ✅ | 69.2       | 2           | 2            | below threshold: hold               |
| ✅ | 69.25      | 2           | 2            | exactly threshold: hold             |
| ✅ | 69.3       | 2           | 3            | above threshold: rise               |

### Rise Limit

| ☑️ | **current** | **target** | **expected** | **behaviour**        |
| -- | ----------- | ---------- | ------------ | -------------------- |
| ✅ | 0           | 0          | 0            | unchanged            |
| ✅ | 2           | 2          | 2            | unchanged            |
| ✅ | 2           | 3          | 3            | rise one             |
| ✅ | 2           | 4          | 3            | rise limited         |
| ✅ | 2           | 8          | 3            | large spike limited  |
| ✅ | 7           | 8          | 8            | rise to maximum      |
| ✅ | 5           | 4          | 4            | fall one             |
| ✅ | 5           | 2          | 2            | large fall immediate |
| ✅ | 8           | 0          | 0            | fall to minimum      |

### Fall Limit

| ☑️ | **current** | **target** | **expected** | **behaviour**        |
| -- | ----------- | ---------- | ------------ | -------------------- |
| ✅ | 0           | 0          | 0            | unchanged            |
| ✅ | 3           | 3          | 3            | unchanged            |
| ✅ | 3           | 2          | 2            | fall one             |
| ✅ | 3           | 1          | 2            | fall limited         |
| ✅ | 8           | 1          | 7            | large spike limited  |
| ✅ | 1           | 0          | 0            | fall to minimum      |
| ✅ | 5           | 6          | 6            | rise one             |
| ✅ | 5           | 2          | 4            | large fall immediate |
| ✅ | 8           | 0          | 7            | fall to minimum      |


### Sequence 
| ☑️ | **current**  | **sequence** | **expected** | **behaviour**        |
| -- | -----------  | ------------ | -------------------- |
|    | 1            | quiet, quiet, bang! quiet | 2; 1    | single loud noise does not max out |


## Wifi 

| Test    | Action                                      | Verify                                 |
| ------- | ------------------------------------------- | -------------------------------------- |
| WIFI-01 | Normal startup                              | Connects and acquires IP               |
| WIFI-02 | Start Swift with router unavailable         | Recovers when router becomes available |
| WIFI-03 | Switch off router while connected           | Detects disconnection                  |
| WIFI-04 | Switch router back on                       | Reconnects and acquires IP             |
| WIFI-05 | Repeat disconnect/reconnect several times   | HTTP and mDNS remain functional        |
| WIFI-06 | Configure incorrect password                | Observe retry behaviour                |
| WIFI-07 | Leave Wi-Fi unavailable for several minutes | Heartbeat continues functioning        |

## Board Status Webserver
### Unit (ish) tests
#### OpenWeather client
- [x] OW-01 — Valid API key — successful retrieval
- [x] OW-02 — Invalid API key — HTTP 401
- [x] OW-03 — DNS failure "http://weather-test.invalid/"
- [x] OW-04 — Connection failure http://192.168.2.17:9898
- [x] OW-05 — Response timeout

#### Wi-Fi and concurrency
- [x] WF-01 — Wi-Fi unavailable at boot
- [x] WF-02 — Wi-Fi becomes available
- [x] WF-03 — Wi-Fi disconnects during operation
- [x] WF-04 — Wi-Fi reconnects
- [x] RT-01 — Heartbeat continues during HTTP request
- [x] RT-02 — Heartbeat continues during HTTP timeout
- [ ] RT-03 — Weather task stack usage acceptable

####  Board Status Web Server
- [x] WS-01 — GET /api/status
- [x] WS-02 — POST LED on
- [x] WS-03 — POST LED off
- [ ] WS-04 — POST invalid JSON
- [ ] WS-05 — POST missing or invalid parameter
- [x] WS-06 — Browser reflects LED changes from another client

### Integration Tests

#### Web server, /api/status, /api/led
| ID    | Test                   | Expected behaviour                            |
| ----- | ---------------------- | --------------------------------------------- |
| WS-01 | GET `/api/status`      | HTTP 200, valid JSON                          |
| WS-02 | Status board data      | Name, uptime and LED state with correct types |
| WS-03 | Status Wi-Fi data      | All six supplied fields with correct types    |
| WS-04 | Status memory data     | Positive integer flash size                   |
| WS-05 | POST `/api/led` on     | HTTP 200, `led_on: true`                      |
| WS-06 | POST `/api/led` off    | HTTP 200, `led_on: false`                     |
| WS-07 | LED state persistence  | Subsequent status request reflects change     |
| WS-08 | GET `/uptime`          | HTTP 200, non-negative integer                |
| WS-09 | Uptime progression     | Uptime increases between requests             |
| WS-10 | GET `/`                | HTTP 200, HTML content                        |
| WS-11 | POST malformed JSON    | HTTP 400, LED unchanged                       |
| WS-12 | POST missing `on`      | HTTP 400, LED unchanged                       |
| WS-13 | POST invalid `on` type | HTTP 400, LED unchanged                       |

### /api/status with openweather
| ID   | Test                   | Expected behaviour                             |
| ---- | ---------------------- | ---------------------------------------------- |
| OW01 | Weather object         | Present and valid JSON object                  |
| OW02 | Required fields        | All seven fields present                       |
| OW03 | Timezone               | Non-empty string                               |
| OW04 | Temperature            | Finite numeric value                           |
| OW05 | Feels-like temperature | Finite numeric value                           |
| OW06 | Condition              | Non-empty string                               |
| OW07 | Description            | String                                         |
| OW08 | Icon                   | String                                         |
| OW09 | Retrieval timestamp    | Positive integer or null                       |
| OW10 | Timestamp plausibility | Not before 2024 or significantly in the future |
| OW11 | Repeated retrieval     | Timestamp does not go backwards                |