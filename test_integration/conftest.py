import pytest
import requests


def pytest_addoption(parser):
    parser.addoption(
        "--base-url",
        default="http://localhost:8180",
        help="Base URL of the ESP32 web server"
    )
    parser.addoption(
        "--climate",
        choices=["present", "absent"],
        default="absent",
        help="Expected climate sensor availability"
    )

@pytest.fixture(scope="session")
def base_url(request):
    return request.config.getoption("--base-url").rstrip("/")


@pytest.fixture(scope="session")
def client():
    with requests.Session() as session:
        yield session


@pytest.fixture(scope="session")
def climate_expected(request):
    return request.config.getoption("--climate") == "present"


@pytest.fixture
def get_status(client, base_url):
    def retrieve():
        response = client.get(
            f"{base_url}/api/status",
            timeout=10
        )
        assert response.status_code == 200
        return response.json()

    return retrieve


@pytest.fixture
def restore_led(client, base_url, get_status):
    original_state = get_status()["board"]["led_on"]

    yield

    response = client.post(
        f"{base_url}/api/led",
        json={"on": original_state},
        timeout=10
    )

    assert response.status_code == 200
    assert response.json()["led_on"] is original_state