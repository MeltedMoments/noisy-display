// status_page.cpp

#include <Arduino.h>

static const char *HEADER_TEMPLATE  = R"raw(
<!DOCTYPE html>
<html>
<head>
    <title>{{board_name}} Status</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
    .testbtn {
    background-color: #04AA6D;
    color: white;
    font-size: 15px;
    padding: 12px;
    border: none;
    border-radius: 5px;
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
    <h1>{{board_name}} Status</h1>

    <p id="status">Waiting...</p>

    <script>
        async function updateStatus() {
            const response = await fetch("/api/status");
            const data = await response.json();
            document.getElementById("status").textContent = 
                JSON.stringify(data);
        }   

        updateStatus();     
    </script>

    <button class="testbtn" type="button" onclick="updateStatus()">>Update</button>
</body>
)raw";

    // <p>Hello from {{board_name}}!</p>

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
