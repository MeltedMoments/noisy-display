import os

import pytest
import requests

# -----------------------------------------
# Setup and helpers
# -----------------------------------------
BASE_URL = os.getenv(
    "BOARDSTATUS_URL",
    "http://swift.local"
)

LOGGING_URL = f"{BASE_URL}/api/logging/level"

TIMEOUT = 5

LOG_LEVELS = [
    "NONE",
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG",
    "VERBOSE",
    "TRACE",
]

TEST_TAG = "ApiLogTest"
SECOND_TAG = "ApiLogTest2"
UNKNOWN_TAG = "ApiUnknown"


def get_level(tag=None):
    params = {} if tag is None else {"tag": tag}
    
    print(LOGGING_URL)

    return requests.get(
        LOGGING_URL,
        params=params,
        timeout=TIMEOUT,
    )


def set_level(level, tag=None):
    payload = {"level": level}

    if tag is not None:
        payload["tag"] = tag

    return requests.post(
        LOGGING_URL,
        json=payload,
        timeout=TIMEOUT,
    )


def assert_level_response(response, level, tag=None):
    assert response.status_code == 200

    data = response.json()

    assert data["level"] == level

    if tag is None:
        assert "tag" not in data
    else:
        assert data["tag"] == tag

@pytest.fixture(autouse=True)
def restore_default_level():
    response = get_level()
    assert response.status_code == 200

    original_level = response.json()["level"]

    yield

    response = set_level(original_level)
    assert response.status_code == 200

# -----------------------------------------
# Retrieval tests
# -----------------------------------------
def test_get_default_level():
    response = get_level()

    assert response.status_code == 200

    data = response.json()

    assert data["level"] in LOG_LEVELS
    assert "tag" not in data


def test_get_unknown_component():
    assert set_level("WARNING").status_code == 200

    assert_level_response(
        get_level(UNKNOWN_TAG),
        "WARNING",
        UNKNOWN_TAG,
    )


def test_get_component_override():
    assert set_level("DEBUG", TEST_TAG).status_code == 200

    assert_level_response(
        get_level(TEST_TAG),
        "DEBUG",
        TEST_TAG,
    )

# -----------------------------------------
# Modification tests
# -----------------------------------------
@pytest.mark.parametrize("level", LOG_LEVELS)
def test_set_default_level(level):
    assert_level_response(
        set_level(level),
        level,
    )

    assert_level_response(
        get_level(),
        level,
    )


@pytest.mark.parametrize("level", LOG_LEVELS)
def test_set_component_level(level):
    assert_level_response(
        set_level(level, TEST_TAG),
        level,
        TEST_TAG,
    )

    assert_level_response(
        get_level(TEST_TAG),
        level,
        TEST_TAG,
    )


def test_update_component_override():
    assert set_level("DEBUG", TEST_TAG).status_code == 200
    assert set_level("TRACE", TEST_TAG).status_code == 200

    assert_level_response(
        get_level(TEST_TAG),
        "TRACE",
        TEST_TAG,
    )    

# -----------------------------------------
# Modification tests
# -----------------------------------------
def test_component_override_preserves_default():
    assert set_level("WARNING").status_code == 200
    assert set_level("TRACE", TEST_TAG).status_code == 200

    assert_level_response(get_level(), "WARNING")


def test_default_change_preserves_override():
    assert set_level("INFO").status_code == 200
    assert set_level("TRACE", TEST_TAG).status_code == 200

    assert set_level("ERROR").status_code == 200

    assert_level_response(
        get_level(TEST_TAG),
        "TRACE",
        TEST_TAG,
    )


def test_components_are_independent():
    assert set_level("DEBUG", TEST_TAG).status_code == 200
    assert set_level("WARNING", SECOND_TAG).status_code == 200

    assert_level_response(
        get_level(TEST_TAG),
        "DEBUG",
        TEST_TAG,
    )

    assert_level_response(
        get_level(SECOND_TAG),
        "WARNING",
        SECOND_TAG,
    )


def test_unknown_component_follows_default():
    assert set_level("INFO").status_code == 200

    assert_level_response(
        get_level(UNKNOWN_TAG),
        "INFO",
        UNKNOWN_TAG,
    )

    assert set_level("ERROR").status_code == 200

    assert_level_response(
        get_level(UNKNOWN_TAG),
        "ERROR",
        UNKNOWN_TAG,
    )