# import os

import pytest
# import requests

# -----------------------------------------
# Setup and helpers
# -----------------------------------------
# BASE_URL = os.getenv(
#     "BOARDSTATUS_URL",
#     "http://192.168.2.17"
#     # "http://swift.local"
# )

# LOGGING_URL = f"{BASE_URL}/api/logging/level"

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

@pytest.fixture(scope="module")
def logging_url(base_url):
    return f"{base_url}/api/logging/level"


@pytest.fixture(scope="module")
def get_level(client, logging_url):
    def retrieve(tag=None):
        params = {} if tag is None else {"tag": tag}

        return client.get(
            logging_url,
            params=params,
            timeout=TIMEOUT,
        )

    return retrieve


@pytest.fixture(scope="module")
def set_level(client, logging_url):
    def update(level, tag=None):
        payload = {"level": level}

        if tag is not None:
            payload["tag"] = tag

        return client.post(
            logging_url,
            json=payload,
            timeout=TIMEOUT,
        )

    return update

# def get_level(tag=None):
#     params = {} if tag is None else {"tag": tag}
    
#     print(LOGGING_URL)

#     return requests.get(
#         LOGGING_URL,
#         params=params,
#         timeout=TIMEOUT,
#     )


# def set_level(level, tag=None):
#     payload = {"level": level}

#     if tag is not None:
#         payload["tag"] = tag

#     return requests.post(
#         LOGGING_URL,
#         json=payload,
#         timeout=TIMEOUT,
#     )


def assert_level_response(response, level, tag=None):
    assert response.status_code == 200

    data = response.json()

    assert data["level"] == level

    if tag is None:
        assert "tag" not in data
    else:
        assert data["tag"] == tag

@pytest.fixture(scope="module", autouse=True)
def restore_default_level(get_level, set_level):
    response = get_level()
    assert response.status_code == 200

    original_level = response.json()["level"]

    yield

    response = set_level(original_level)
    assert response.status_code == 200

# -----------------------------------------
# Retrieval tests
# -----------------------------------------
def test_get_default_level(get_level):
    response = get_level()

    assert response.status_code == 200

    data = response.json()

    assert data["level"] in LOG_LEVELS
    assert "tag" not in data


def test_get_unknown_component(get_level, set_level):
    assert set_level("WARNING").status_code == 200

    assert_level_response(
        get_level(UNKNOWN_TAG),
        "WARNING",
        UNKNOWN_TAG,
    )


def test_get_component_override(get_level, set_level):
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
def test_set_default_level(level, get_level, set_level):
    assert_level_response(
        set_level(level),
        level,
    )

    assert_level_response(
        get_level(),
        level,
    )


@pytest.mark.parametrize("level", LOG_LEVELS)
def test_set_component_level(level, get_level, set_level):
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


def test_update_component_override(get_level, set_level):
    assert set_level("DEBUG", TEST_TAG).status_code == 200
    assert set_level("TRACE", TEST_TAG).status_code == 200

    assert_level_response(
        get_level(TEST_TAG),
        "TRACE",
        TEST_TAG,
    )    

# -----------------------------------------
# Independence and inheritance tests
# -----------------------------------------
def test_component_override_preserves_default(get_level, set_level):
    assert set_level("WARNING").status_code == 200
    assert set_level("TRACE", TEST_TAG).status_code == 200

    assert_level_response(get_level(), "WARNING")


def test_default_change_preserves_override(get_level, set_level):
    assert set_level("INFO").status_code == 200
    assert set_level("TRACE", TEST_TAG).status_code == 200

    assert set_level("ERROR").status_code == 200

    assert_level_response(
        get_level(TEST_TAG),
        "TRACE",
        TEST_TAG,
    )


def test_components_are_independent(get_level, set_level):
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


def test_unknown_component_follows_default(get_level, set_level):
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


# -----------------------------------------
# Invalid values
# -----------------------------------------
@pytest.mark.parametrize("level", [
    "",
    "INVALID",
    "debug",
    "Trace",
    "6",
    6,
    -1,
    True,
    None,
    [],
    {},
])
def test_invalid_level(level, set_level):
    response = set_level(level)

    assert response.status_code == 400


@pytest.mark.parametrize("tag", [
    "",
    "A" * 25,
])
def test_get_invalid_tag(tag, get_level):
    response = get_level(tag)

    assert response.status_code == 400


@pytest.mark.parametrize("tag", [
    "",
    "A" * 25,
    123,
    True,
    None,
    [],
    {},
])
def test_set_invalid_tag(tag, client, logging_url):
    response = client.post(
        logging_url,
        json={
            "tag": tag,
            "level": "DEBUG",
        },
        timeout=TIMEOUT,
    )

    assert response.status_code == 400    


# -----------------------------------------
# Missing fields, malformed JSON
# -----------------------------------------
@pytest.mark.parametrize("payload", [
    {},
    {"tag": TEST_TAG},
    [],
    "DEBUG",
])
def test_invalid_payload(payload, client, logging_url):
    response = client.post(
        logging_url,
        json=payload,
        timeout=TIMEOUT,
    )

    assert response.status_code == 400


def test_malformed_json(client, logging_url):
    response = client.post(
        logging_url,
        data='{"level":',
        headers={"Content-Type": "application/json"},
        timeout=TIMEOUT,
    )

    assert response.status_code == 400


def test_empty_request_body(client, logging_url):
    response = client.post(
        logging_url,
        headers={"Content-Type": "application/json"},
        timeout=TIMEOUT,
    )

    assert response.status_code == 400


# -----------------------------------------
# Invalid requests
# -----------------------------------------
def test_invalid_request_preserves_default(get_level, set_level):
    assert set_level("INFO").status_code == 200

    assert set_level("INVALID").status_code == 400

    assert_level_response(get_level(), "INFO")


def test_invalid_request_preserves_override(get_level, set_level):
    assert set_level("DEBUG", TEST_TAG).status_code == 200

    assert set_level("INVALID", TEST_TAG).status_code == 400

    assert_level_response(
        get_level(TEST_TAG),
        "DEBUG",
        TEST_TAG,
    )


def test_invalid_tag_preserves_default(get_level, set_level):
    assert set_level("INFO").status_code == 200

    assert set_level("TRACE", "").status_code == 400

    assert_level_response(get_level(), "INFO")    