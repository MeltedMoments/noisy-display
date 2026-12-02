import pytest


@pytest.mark.parametrize("state", [True, False])
def test_set_led(client, base_url, restore_led, state):
    response = client.post(
        f"{base_url}/api/led",
        json={"on": state},
        timeout=10
    )

    assert response.status_code == 200
    assert response.json()["led_on"] is state


@pytest.mark.parametrize("state", [True, False])
def test_led_state_persists(
    client, base_url, get_status, restore_led, state
):
    response = client.post(
        f"{base_url}/api/led",
        json={"on": state},
        timeout=10
    )

    assert response.status_code == 200
    assert get_status()["board"]["led_on"] is state


def test_malformed_json(
    client, base_url, get_status, restore_led
):
    before = get_status()["board"]["led_on"]

    response = client.post(
        f"{base_url}/api/led",
        data='{"on":',
        headers={"Content-Type": "application/json"},
        timeout=10
    )

    assert response.status_code == 400
    assert get_status()["board"]["led_on"] is before


@pytest.mark.parametrize("payload", [
    {},
    {"something_else": True},
    {"on": None},
    {"on": "true"},
    {"on": "false"},
    {"on": 1},
    {"on": 0},
    {"on": []},
    {"on": {}},
])
def test_invalid_led_parameter(
    client, base_url, get_status, restore_led, payload
):
    before = get_status()["board"]["led_on"]

    response = client.post(
        f"{base_url}/api/led",
        json=payload,
        timeout=10
    )

    assert response.status_code == 400
    assert get_status()["board"]["led_on"] is before