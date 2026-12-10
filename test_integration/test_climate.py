import math
import time

import pytest


@pytest.fixture
def get_climate(get_status, climate_expected):
    if not climate_expected:
        pytest.skip("No climate sensor expected")

    deadline = time.monotonic() + 20

    while time.monotonic() < deadline:
        climate = get_status()["climate"]

        if climate["available"]:
            return climate

        time.sleep(1)

    pytest.fail("Climate reading not available within 20s")


def test_climate_contract(get_status):
    data = get_status()

    assert "climate" in data

    climate = data["climate"]

    assert isinstance(climate, dict)
    assert type(climate["available"]) is bool

    if climate["available"]:
        required_fields = {
            "sensor",
            "temperature",
            "humidity",
            "last_retrieved",
        }

        assert required_fields.issubset(climate.keys())    


def test_climate_present(get_climate):
    assert get_climate["available"] is True


def test_climate_absent(get_status, climate_expected):
    if climate_expected:
        pytest.skip("Climate sensor expected")

    climate = get_status()["climate"]

    assert climate["available"] is False


def test_climate_sensor(get_climate):
    assert isinstance(get_climate["sensor"], str)
    assert get_climate["sensor"] == "aht20"


@pytest.mark.parametrize("field", [
    "temperature",
    "humidity",
])
def test_climate_measurement_type(get_climate, field):
    value = get_climate[field]

    assert type(value) in (int, float)
    assert math.isfinite(value)


def test_climate_temperature_range(get_climate):
    temperature = get_climate["temperature"]

    assert -40 <= temperature <= 85


def test_climate_humidity_range(get_climate):
    humidity = get_climate["humidity"]

    assert 0 <= humidity <= 100


def test_climate_timestamp(get_climate):
    timestamp = get_climate["last_retrieved"]

    assert timestamp is None or (
        type(timestamp) is int and timestamp > 0
    )


def test_climate_timestamp_plausibility(get_climate):
    timestamp = get_climate["last_retrieved"]

    if timestamp is None:
        pytest.skip("Board clock not yet available")

    assert timestamp >= 1704067200
    assert timestamp <= time.time() + 60


def test_climate_periodic_retrieval(get_status, get_climate):
    initial_timestamp = get_climate["last_retrieved"]

    if initial_timestamp is None:
        pytest.skip("Board clock not yet available")

    deadline = time.monotonic() + 25

    while time.monotonic() < deadline:
        climate = get_status()["climate"]

        assert climate["available"] is True

        timestamp = climate["last_retrieved"]

        if timestamp is not None and timestamp > initial_timestamp:
            return

        time.sleep(1)

    pytest.fail("Climate reading was not refreshed within 25s")            