// status_page.cpp

#include <Arduino.h>

static const char *HEADER_TEMPLATE  = R"raw(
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
            <td id="led">--</td>
        </tr>
    </table>    
    <script>
        async function updateStatus() {
            const response = await fetch("/api/status");
            const data = await response.json();
            document.getElementById("board").textContent = 
                data.board;
            document.getElementById("uptime").textContent = 
                Math.floor(data.uptime_ms / 1000) + " seconds";
            document.getElementById("wifi").textContent = 
                data.wifi.wifi_connected ? "Connected" : "Disconnected";
            document.getElementById("ssid").textContent = 
                data.wifi.ssid;
            document.getElementById("ip").textContent = 
                data.wifi.ip;
            document.getElementById("led").textContent = 
                data.led_on ? "On" : "Off";

            document.getElementById("status").textContent = 
                JSON.stringify(data);
        }   

        setInterval(updateStatus, 5000);     
    </script>

    <button class="testbtn" type="button" onclick="updateStatus()">Refresh status</button>
</body>
)raw";

    // <p>Hello from {{board_name}}!</p>
    // <p id="status">Waiting...</p>
    // <p>Board: <span id="board">--</span></p>
    // <p>Uptime: <span id="uptime">--</span></p>
    // <p>WiFi: <span id="wifi">--</span></p>
    // <p>SSID: <span id="ssid">--</span></p>
    // <p>IP: <span id="ip">--</span></p>

String fill_template(String data, const char* board_name) {
    data.replace("{{board_name}}", board_name);
    return data;
}

String index_header(const char* board_name) {
    return fill_template(HEADER_TEMPLATE, board_name);
}

String index_body(const char* board_name) {
    return fill_template(BODY_TEMPLATE, board_name);
}

String index_page() {
    const char* board_name = "Swift";
    String html_page = index_header(board_name);
    html_page += index_body(board_name);
    html_page += "</html>";
    return html_page;
}
