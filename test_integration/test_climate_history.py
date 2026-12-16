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
