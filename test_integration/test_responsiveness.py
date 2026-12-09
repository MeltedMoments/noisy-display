import time


def test_repeated_status_requests(get_status):
    previous_uptime = None

    for _ in range(20):
        data = get_status()

        uptime = data["board"]["uptime_ms"]

        if previous_uptime is not None:
            assert uptime >= previous_uptime

        previous_uptime = uptime


def test_status_response_time(get_status):
    start = time.perf_counter()

    get_status()

    elapsed = time.perf_counter() - start

    assert elapsed < 2.0, (
        f"Status request took {elapsed:.3f}s"
    )


def test_sustained_status_polling(get_status):
    for _ in range(20):
        start = time.perf_counter()

        get_status()

        elapsed = time.perf_counter() - start

        assert elapsed < 2.0, (
            f"Status request took {elapsed:.3f}s"
        )

        time.sleep(0.25)    