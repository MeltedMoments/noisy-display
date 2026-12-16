# test_climate_history.py

import math
import time
import pytest

HISTORY_PATH = "/api/climate/history"
SAMPLE_INTERVAL = 15
SAMPLE_TIMEOUT = SAMPLE_INTERVAL + 5
POLL_INTERVAL = 1

# ------------------------
#  Test helpers
# ------------------------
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


def wait_for_climate_history(
    client,
    base_url,
    condition,
    timeout=SAMPLE_TIMEOUT,
):
    deadline = time.monotonic() + timeout

    while True:
        history = get_climate_history(client, base_url)

        if condition(history):
            return history

        if time.monotonic() >= deadline:
            pytest.fail(
                f"Climate history condition not met "
                f"within {timeout} seconds"
            )

        time.sleep(POLL_INTERVAL)



# ------------------------
#  Endpoint tests
# ------------------------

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


# ------------------------
#  Limit parameter tests
# ------------------------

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


# ------------------------
#  Sensor-dependent tests
# ------------------------
def test_climate_history_sensor_absent(
    client, base_url, climate_expected
):
    if climate_expected:
        pytest.skip("Climate sensor expected")

    history = get_climate_history(client, base_url)

    assert history == []


def test_climate_history_sensor_present(
    client, base_url, climate_expected
):
    if not climate_expected:
        pytest.skip("No climate sensor expected")

    history = wait_for_climate_history(
        client,
        base_url,
        condition=lambda history: len(history) > 0,
    )

    assert len(history) > 0    


# ------------------------
#  Periodic-recording tests
# ------------------------

# verify that the board continues recording samples without any intervention from the client by checking the timestamp
def test_climate_history_periodic_recording(
    client, base_url, climate_expected
):
    if not climate_expected:
        pytest.skip("No climate sensor expected")

    before = wait_for_climate_history(
        client,
        base_url,
        condition=lambda history: len(history) > 0,
    )

    last_timestamp = before[-1]["timestamp"]

    after = wait_for_climate_history(
        client,
        base_url,
        condition=lambda history: (
            bool(history)
            and history[-1]["timestamp"] > last_timestamp
        ),
    )

    assert after[-1]["timestamp"] > last_timestamp


# verify that samples are being recorded at approximately the configured interval.
def test_climate_history_sampling_interval(
    client, base_url, climate_expected
):
    if not climate_expected:
        pytest.skip("No climate sensor expected")

    history = wait_for_climate_history(
        client,
        base_url,
        condition=lambda history: len(history) >= 2,
        timeout=2 * SAMPLE_INTERVAL + 5,
    )

    previous = history[-2]["timestamp"]
    latest = history[-1]["timestamp"]

    interval = latest - previous

    assert interval == pytest.approx(
        SAMPLE_INTERVAL, abs=2
    )    

# Recording a new sample doesn't accidentally discard or modify the previous sample.
def test_climate_history_retains_samples(
    client, base_url, climate_expected
):
    if not climate_expected:
        pytest.skip("No climate sensor expected")

    before = wait_for_climate_history(
        client,
        base_url,
        condition=lambda history: len(history) > 0,
    )

    last_sample = before[-1]
    last_timestamp = last_sample["timestamp"]

    after = wait_for_climate_history(
        client,
        base_url,
        condition=lambda history: (
            bool(history)
            and history[-1]["timestamp"] > last_timestamp
        ),
    )

    assert last_sample in after    