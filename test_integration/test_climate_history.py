# test_climate_history.py

import math
import pytest

HISTORY_PATH = "/api/climate/history"

def get_climate_history(client, base_url, params=None):
    response = client.get(
        f"{base_url}{HISTORY_PATH}",
        params=params,
        timeout=10,
    )

    assert response.status_code == 200
    assert "application/json" in response.headers["Content-Type"]

    data = response.json()

    assert isinstance(data, dict)
    assert "climate_history" in data
    assert isinstance(data["climate_history"], list)

    return data["climate_history"]


def test_climate_history_endpoint(client, base_url):
    get_climate_history(client, base_url)



def test_climate_history_sample_structure(client, base_url):
    history = get_climate_history(client, base_url)

    if not history:
        pytest.skip("No climate history available")

    for sample in history:
        assert isinstance(sample, dict)
        assert "timestamp" in sample
        assert "temperature" in sample
        assert "humidity" in sample


def test_climate_history_sample_values(client, base_url):
    history = get_climate_history(client, base_url)

    if not history:
        pytest.skip("No climate history available")

    for sample in history:
        timestamp = sample["timestamp"]
        temperature = sample["temperature"]
        humidity = sample["humidity"]

        assert type(timestamp) is int
        assert timestamp > 0

        assert type(temperature) in (int, float)
        assert math.isfinite(temperature)
        assert -40 <= temperature <= 85

        assert type(humidity) in (int, float)
        assert math.isfinite(humidity)
        assert 0 <= humidity <= 100


def test_climate_history_chronological_order(client, base_url):
    history = get_climate_history(client, base_url)

    if len(history) < 2:
        pytest.skip("Insufficient climate history")

    timestamps = [sample["timestamp"] for sample in history]

    assert timestamps == sorted(timestamps)


@pytest.mark.parametrize("limit", [1, 2, 5, 10])
def test_climate_history_limit(client, base_url, limit):
    history = get_climate_history(
        client, base_url, params={"limit": limit}
    )

    assert len(history) <= limit


def test_climate_history_limit_returns_latest(client, base_url):
    before = get_climate_history(client, base_url)

    if len(before) < 3:
        pytest.skip("Insufficient climate history")

    limited = get_climate_history(
        client, base_url, params={"limit": 2}
    )

    after = get_climate_history(client, base_url)

    assert len(limited) == 2

    assert (
        limited == before[-2:]
        or limited == after[-2:]
    )


def test_climate_history_large_limit(client, base_url):
    history = get_climate_history(
        client, base_url, params={"limit": 1000000}
    )

    assert len(history) <= 1000000


@pytest.mark.parametrize(
    "limit",
    ["0", "-1", "abc", "1.5", "10abc", ""],
)
def test_climate_history_invalid_limit(client, base_url, limit):
    response = client.get(
        f"{base_url}{HISTORY_PATH}",
        params={"limit": limit},
        timeout=10,
    )

    assert response.status_code == 400