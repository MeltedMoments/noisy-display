import math
import time

import pytest


WEATHER_TIMEOUT_S = 60
WEATHER_POLL_INTERVAL_S = 2
MIN_VALID_TIMESTAMP = 1704067200
CLOCK_TOLERANCE_S = 60

REQUIRED_FIELDS = {
    "timezone",
    "temperature",
    "feels_like",
    "condition",
    "description",
    "icon",
    "last_retrieved",
}


@pytest.fixture(scope="function")
def get_weather(get_status):
    """Wait for the first available weather snapshot."""

    def retrieve():
        deadline = time.monotonic() + WEATHER_TIMEOUT_S

        while True:
            status = get_status()

            assert "weather" in status

            weather = status["weather"]

            if weather is not None:
                assert isinstance(weather, dict)
                return weather

            if time.monotonic() >= deadline:
                pytest.fail(
                    "Weather data not available within "
                    f"{WEATHER_TIMEOUT_S} seconds"
                )

            time.sleep(WEATHER_POLL_INTERVAL_S)

    return retrieve


# OW01
def test_weather_object(get_weather):
    weather = get_weather()

    assert isinstance(weather, dict)


# OW02
def test_weather_required_fields(get_weather):
    weather = get_weather()

    missing = REQUIRED_FIELDS - weather.keys()

    assert not missing, f"Missing weather fields: {missing}"


# OW03
def test_weather_timezone(get_weather):
    timezone = get_weather()["timezone"]

    assert isinstance(timezone, str)
    assert timezone.strip()


# OW04, OW05
@pytest.mark.parametrize(
    "field",
    ["temperature", "feels_like"],
)
def test_weather_temperature(get_weather, field):
    value = get_weather()[field]

    assert type(value) in (int, float)
    assert math.isfinite(value)


# OW06
def test_weather_condition(get_weather):
    condition = get_weather()["condition"]

    assert isinstance(condition, str)
    assert condition.strip()


# OW07, OW08
@pytest.mark.parametrize(
    "field",
    ["description", "icon"],
)
def test_weather_optional_strings(get_weather, field):
    value = get_weather()[field]

    assert isinstance(value, str)


# OW09
def test_weather_timestamp_type(get_weather):
    timestamp = get_weather()["last_retrieved"]

    if timestamp is not None:
        assert type(timestamp) is int
        assert timestamp > 0


# OW10
def test_weather_timestamp_plausibility(get_weather):
    timestamp = get_weather()["last_retrieved"]

    if timestamp is None:
        pytest.skip("Board clock not synchronised")

    assert timestamp >= MIN_VALID_TIMESTAMP
    assert timestamp <= time.time() + CLOCK_TOLERANCE_S


# OW11
def test_weather_timestamp_progression(get_weather):
    first = get_weather()["last_retrieved"]

    time.sleep(2)

    second = get_weather()["last_retrieved"]

    if first is None or second is None:
        pytest.skip("Board clock not synchronised")

    assert second >= first


def test_weather_timestamp_contract(get_status):
    weather = get_status()["weather"]

    if weather is None:
        pytest.skip("Weather not yet available")

    timestamp = weather["last_retrieved"]

    assert timestamp is None or (
        type(timestamp) is int and timestamp > 0
    )

def test_weather_availability_contract(get_status):
    data = get_status()

    assert "weather" in data

    weather = data["weather"]

    if weather is None:
        return

    assert isinstance(weather, dict)

    assert REQUIRED_FIELDS.issubset(weather.keys())    
