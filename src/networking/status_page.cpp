// status_page.cpp

static const char *index_html = R"raw(
<!DOCTYPE html>
<html>
<head>
    <title>Swift Status</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
</head>
<body>
    <h1>Swift Status</h1>
    <p>Hello from Swift!</p>
</body>
</html>
)raw";

const char* index_page() {
    return index_html;
}