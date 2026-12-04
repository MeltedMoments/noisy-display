// status_page.cpp

#include <Arduino.h>

static const char* TEST_PAGE  = R"raw(
<!DOCTYPE html>
<html>
<head>
    <title>Hello!</title>
</head>
<body>
<h1>Hello from the Time Machine</h1>
</body>
)raw";

static const char* HEADER_TEMPLATE  = R"raw(
<!DOCTYPE html>
<html>
<head>
    <title>{{board_name}} Status</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body {
            font-family: sans-serif;
            margin: 30px;
        }

        table {
            border-collapse: collapse;
            min-width: 280px;
        }

        th, td {
            padding: 10px;
            border-bottom: 1px solid #ddd;
            text-align: left;
        }

        th {
            background-color: #eee;
        }

        .testbtn {
            background-color: #04AA6D;
            color: white;
            font-size: 15px;
            padding: 12px;
            border: none;
            border-radius: 2px;
            cursor: pointer;
        }

        .testbtn:hover {
            background-color: #059862;
        }

    </style>

</head>
)raw";

static const char *BODY_TEMPLATE  = R"raw(
<body>
    <h1>Board Status</h1>

    <table>
        <tr>
            <th>Board</th>
            <td id="board">--</td>
        </tr>
        <tr>
            <th>Uptime</th>
            <td id="uptime">--</td>
        </tr>
        <tr>
            <th>WiFi</th>
            <td id="wifi">--</td>
        </tr>
        <tr>
            <th>SSID</th>
            <td id="ssid">--</td>
        </tr>
        <tr>
            <th>IP address</th>
            <td id="ip">--</td>
        </tr>
        <tr>
            <th>LED</th>
            <td id="led_switch">
                <label>
                <input type="checkbox" id="led"
                        onchange="setLed(this.checked)">
                On-board LED
                </label>
            </td>
        </tr>
    </table>    

    <h2>Outside weather</h1>

    <table>
        <tr>
            <th>Temperature</th>
            <td id="temperature">--</td>
        </tr>
        <tr>
            <th>Feels like</th>
            <td id="feels_like">--</td>
        </tr>
        <tr>
            <th>Description</th>
            <td id="description">--</td>
        </tr>
        <tr>
            <th>Last retrieved</th>
            <td id="last_retrieved">--</td>
        </tr>
        <tr>
            <th>API status</th>
            <td id="weather_status">--</td>
        </tr>
    </table>

    <script>
        function msToTime(duration) {
            var milliseconds = parseInt((duration%1000)/100)
                , seconds = parseInt((duration/1000)%60)
                , minutes = parseInt((duration/(1000*60))%60)
                , hours = parseInt((duration/(1000*60*60))%24);

            hours = (hours < 10) ? "0" + hours : hours;
            minutes = (minutes < 10) ? "0" + minutes : minutes;
            seconds = (seconds < 10) ? "0" + seconds : seconds;

            return hours + ":" + minutes + ":" + seconds + "." + milliseconds;
        }

        function format_timestamp(timestamp) {
            if (timestamp === null) {
                return "Retrieval time unavailable";
            }
            return new Date(timestamp * 1000).toLocaleString();
        }        

        async function setLed(on) {
            const response = await fetch("/api/led", {
                method: "POST",
                headers: {
                'Accept': 'application/json',
                'Content-Type': 'application/json'
                },
                 body: JSON.stringify({ on: on })
            });

            if (!response.ok) {
                console.error("LED command failed");
            }

            await updateStatus();
        }

        async function updateStatus() {
            const response = await fetch("/api/status");
            const data = await response.json();

            document.getElementById("board").textContent = 
                data.board.name;
            document.getElementById("uptime").textContent = 
                msToTime(data.board.uptime_ms);
            document.getElementById("wifi").textContent = 
                data.wifi.wifi_connected ? "Connected" : "Disconnected";
            document.getElementById("ssid").textContent = 
                data.wifi.ssid;
            document.getElementById("ip").textContent = 
                data.wifi.ip;
            document.getElementById("led").checked = 
                data.board.led_on;

            // weather
            document.getElementById("temperature").textContent = 
                data.weather.temperature;
            document.getElementById("feels_like").textContent = 
                data.weather.feels_like;
            document.getElementById("description").textContent = 
                data.weather.description;

            // const retrieved = new Date(
            //     data.weather.last_retrieved * 1000
            // );                
            // const ageSeconds = Math.floor(
            //     Date.now() / 1000 - data.weather.last_retrieved
            // );
            document.getElementById("last_retrieved").textContent = 
                format_timestamp(data.weather.last_retrieved);
        }   

        updateStatus();
        setInterval(updateStatus, 5000);     
    </script>

    <button class="testbtn" type="button" onclick="updateStatus()">Refresh status</button>
</body>
)raw";

static String fill_template(String data, const char* board_name) {
    data.replace("{{board_name}}", board_name);
    return data;
}

static String index_header(const char* board_name) {
    return fill_template(HEADER_TEMPLATE, board_name);
}

static String index_body(const char* board_name) {
    return fill_template(BODY_TEMPLATE, board_name);
}

String index_page() {
    const char* board_name = "Swift";
    String html_page = index_header(board_name);
    html_page += index_body(board_name);
    html_page += "</html>";
    return html_page;
}

String test_page() {
    return TEST_PAGE;
}
