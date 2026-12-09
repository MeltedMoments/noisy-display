import time
import ipaddress


def test_status_response(client, base_url):
    response = client.get(
        f"{base_url}/api/status",
        timeout=10
    )

    assert response.status_code == 200
    assert "application/json" in response.headers["Content-Type"]
    assert isinstance(response.json(), dict)


def test_status_structure(get_status):
    data = get_status()

    assert isinstance(data, dict)

    assert isinstance(data["board"], dict)
    assert isinstance(data["wifi"], dict)
    assert isinstance(data["memory"], dict)

    assert "weather" in data
    assert data["weather"] is None or isinstance(
        data["weather"], dict
    )

def test_board_status(get_status):
    board = get_status()["board"]

    assert isinstance(board["name"], str)
    assert board["name"]

    assert type(board["uptime_ms"]) is int
    assert board["uptime_ms"] >= 0

    assert type(board["led_on"]) is bool

def test_wifi_status(get_status):
    wifi = get_status()["wifi"]

    assert type(wifi["wifi_connected"]) is bool
    assert isinstance(wifi["ssid"], str)
    assert type(wifi["rssi"]) is int
    assert isinstance(wifi["ip"], str)
    assert type(wifi["auto_reconnect"]) is bool


def test_wifi_connected(get_status):
    wifi = get_status()["wifi"]

    assert wifi["wifi_connected"] is True
    assert wifi["ssid"]

    ip = ipaddress.ip_address(wifi["ip"])
    assert not ip.is_unspecified


# def test_wifi_status(get_status):
#     wifi = get_status()["wifi"]

#     assert type(wifi["wifi_connected"]) is bool
#     assert isinstance(wifi["ssid"], str)
#     assert type(wifi["rssi"]) is int
#     assert isinstance(wifi["ip"], str)
#     assert type(wifi["auto_reconnect"]) is bool

#     if wifi["wifi_connected"]:
#         assert wifi["ssid"]
#         ipaddress.ip_address(wifi["ip"])


def test_memory_status(get_status):
    memory = get_status()["memory"]

    assert type(memory["flash_bytes"]) is int
    assert memory["flash_bytes"] > 0


def test_uptime(client, base_url):
    response = client.get(
        f"{base_url}/uptime",
        timeout=10
    )

    assert response.status_code == 200
    assert int(response.text) >= 0


def test_uptime_increases(get_status):
    before = get_status()["board"]["uptime_ms"]

    time.sleep(2)

    after = get_status()["board"]["uptime_ms"]

    assert after > before


def test_root_page(client, base_url):
    response = client.get(
        f"{base_url}/",
        timeout=10
    )

    assert response.status_code == 200
    assert "text/html" in response.headers["Content-Type"]
    assert "<html" in response.text.lower()