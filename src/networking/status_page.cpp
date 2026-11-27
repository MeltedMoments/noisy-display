// status_page.cpp

#include <Arduino.h>

static const char *HEADER_TEMPLATE  = R"raw(
<!DOCTYPE html>
<html>
<head>
    <title>{{board_name}} Status</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
</head>
)raw";
// static const char *index_header = R"raw(
// <!DOCTYPE html>
// <html>
// <head>
//     <title>Swift Status</title>
//     <meta name="viewport" content="width=device-width, initial-scale=1">
// </head>
// )raw";

static const char *BODY_TEMPLATE  = R"raw(
<body>
    <h1>{{board_name}} Status</h1>
    <p>Hello from {{board_name}}!</p>
</body>
)raw";

String fill_template(String data, const char* board_name) {
    // String body = HEADER_TEMPLATE;
    data.replace("{{board_name}}", board_name);
    return data;
}

String index_header(const char* board_name) {
    // String body = BODY_TEMPLATE;
    return fill_template(HEADER_TEMPLATE, board_name);
    // body.replace("{{board_name}}", board_name);
    // return body;
}

String index_body(const char* board_name) {
    // String body = BODY_TEMPLATE;
    return fill_template(BODY_TEMPLATE, board_name);
    // body.replace("{{board_name}}", board_name);
    // return body;
}
    // String body = "<body>";
    // body += "<h1>";
    // body += board_name;
    // body += " Status</h1>";
    // body += "<p>Hello from ";
    // body += "board_name";
    // body += "!</p>";
    // body += "</body>";
    // body += "</html>";

String index_page() {
    const char* board_name = "Swift";
    String html_page = index_header(board_name);
    html_page += index_body(board_name);
    return html_page;
}

