import pytest

# ==== Resource availability
@pytest.mark.parametrize("path", [
    "/",
    "/index.html",
    "/style.css",
    "/reset.css",
    "/js/boardstatus.js",
    "/js/climate-graphs.js",
    "/js/climate.js",
    "/js/config.js",
    "/js/datetime.js",
])

def test_web_resource_available(client, base_url, path):
    response = client.get(f"{base_url}{path}", timeout=10)

    assert response.status_code == 200
    assert len(response.content) > 0

# === Content types
@pytest.mark.parametrize("path, expected_type", [
    ("/", "text/html"),
    ("/index.html", "text/html"),
    ("/style.css", "text/css"),
    ("/reset.css", "text/css"),
    ("/js/boardstatus.js", "application/javascript"),
])
def test_web_resource_content_type(
    client, base_url, path, expected_type
):
    response = client.get(f"{base_url}{path}", timeout=10)

    assert response.status_code == 200

    content_type = response.headers["Content-Type"]
    mime_type = content_type.split(";")[0].strip()

    assert mime_type == expected_type    

# === Resource content
@pytest.mark.parametrize("path, expected_content", [
    ("/", "<!DOCTYPE html>"),
    ("/index.html", "<!DOCTYPE html>"),
    ("/style.css", "--color-background"),
    ("/reset.css", "box-sizing"),
    ("/js/boardstatus.js", "updateStatus"),
])
def test_web_resource_content(
    client, base_url, path, expected_content
):
    response = client.get(f"{base_url}{path}", timeout=10)

    assert response.status_code == 200
    assert expected_content in response.text

# === Root mapping
def test_root_serves_index(client, base_url):
    root = client.get(f"{base_url}/", timeout=10)
    index = client.get(f"{base_url}/index.html", timeout=10)

    assert root.status_code == 200
    assert index.status_code == 200
    assert root.content == index.content

# === Missing resources
@pytest.mark.parametrize("path", [
    "/nonexistent.html",
    "/nonexistent.css",
    "/nonexistent.js",
])
def test_missing_web_resource(client, base_url, path):
    response = client.get(f"{base_url}{path}", timeout=10)

    assert response.status_code == 404