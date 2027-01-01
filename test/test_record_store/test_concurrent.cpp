// test_concurrent.cpp

#include <unity.h>
#include <thread>
#include <atomic>
#include <vector>
#include <algorithm>
#include <cstdint>

#include "record_store_fixture.h"
#include "storage/record_store.h"

static constexpr std::size_t NUM_WRITERS = 4;
static constexpr std::size_t RECORDS_PER_WRITER = 100;
static constexpr std::size_t TOTAL_RECORDS =
    NUM_WRITERS * RECORDS_PER_WRITER;
static constexpr std::size_t NUM_READERS = 4;
static constexpr std::size_t READ_ITERATIONS = 100;
static constexpr std::size_t READ_BATCH_SIZE = 10;    
// --------------------------------------------------
// Helpers
// --------------------------------------------------

static ClimateReading make_concurrent_reading(
    std::size_t writer,
    std::size_t index
) {
    return ClimateReading {
        static_cast<uint32_t>(
            writer * RECORDS_PER_WRITER + index
        ),
        static_cast<float>(writer),
        static_cast<float>(index)
    };
}

static void wait_for_start(
    std::atomic<std::size_t>& ready,
    const std::atomic<bool>& start
) {
    ++ready;

    while (!start.load()) {
        std::this_thread::yield();
    }
}

static void start_workers(
    const std::atomic<std::size_t>& ready,
    std::atomic<bool>& start,
    std::size_t count
) {
    while (ready.load() < count) {
        std::this_thread::yield();
    }

    start.store(true);
}

static void populate_concurrent_store(
    RecordStore<ClimateReading>& store
) {
    std::vector<ClimateReading> records;

    for (std::size_t w = 0; w < NUM_WRITERS; ++w) {
        for (std::size_t i = 0; i < RECORDS_PER_WRITER; ++i) {
            records.push_back(make_concurrent_reading(w, i));
        }
    }

    TEST_ASSERT_TRUE(
        store.append(records.data(), records.size())
    );
}

static bool reading_matches(
    const ClimateReading& actual,
    std::size_t index
) {
    const auto expected = make_concurrent_reading(
        index / RECORDS_PER_WRITER,
        index % RECORDS_PER_WRITER
    );

    return actual.timestamp == expected.timestamp
        && actual.temperature == expected.temperature
        && actual.humidity == expected.humidity;
}

static void assert_all_records_present(
    const RecordStore<ClimateReading>& store
) {
    std::vector<ClimateReading> actual(TOTAL_RECORDS);

    TEST_ASSERT_EQUAL_INT(
        TOTAL_RECORDS,
        store.read(0, actual.data(), actual.size())
    );

    std::sort(
        actual.begin(),
        actual.end(),
        [](const ClimateReading& a,
           const ClimateReading& b) {
            return a.timestamp < b.timestamp;
        }
    );

    for (std::size_t i = 0; i < TOTAL_RECORDS; ++i) {
        const auto expected = make_concurrent_reading(
            i / RECORDS_PER_WRITER,
            i % RECORDS_PER_WRITER
        );

        TEST_ASSERT_EQUAL_UINT32(
            expected.timestamp,
            actual[i].timestamp
        );

        TEST_ASSERT_EQUAL_FLOAT(
            expected.temperature,
            actual[i].temperature
        );

        TEST_ASSERT_EQUAL_FLOAT(
            expected.humidity,
            actual[i].humidity
        );
    }
}

static void assert_batches_contiguous(
    const RecordStore<ClimateReading>& store
) {
    std::vector<ClimateReading> actual(TOTAL_RECORDS);

    TEST_ASSERT_EQUAL_INT(
        TOTAL_RECORDS,
        store.read(0, actual.data(), actual.size())
    );

    for (std::size_t b = 0; b < NUM_WRITERS; ++b) {
        const std::size_t offset =
            b * RECORDS_PER_WRITER;

        const uint32_t first_timestamp =
            actual[offset].timestamp;

        TEST_ASSERT_EQUAL_UINT(
            0, first_timestamp % RECORDS_PER_WRITER
        );

        for (std::size_t i = 0;
             i < RECORDS_PER_WRITER; ++i) {

            TEST_ASSERT_EQUAL_UINT32(
                first_timestamp + i,
                actual[offset + i].timestamp
            );
        }
    }
}
// --------------------------------------------------
// Concurrent threads
// --------------------------------------------------

static void test_concurrent_append() {
    auto store = make_climate_store();
    TEST_ASSERT_TRUE(store.create());

    std::atomic<std::size_t> ready{0};
    std::atomic<bool> start{false};
    std::atomic<std::size_t> failures{0};

    std::vector<std::thread> writers;

    for (std::size_t w = 0; w < NUM_WRITERS; ++w) {
        writers.emplace_back([&, w]() {
            wait_for_start(ready, start);

            for (std::size_t i = 0;
                 i < RECORDS_PER_WRITER; ++i) {

                const auto reading =
                    make_concurrent_reading(w, i);

                if (!store.append(reading)) {
                    ++failures;
                }
            }
        });
    }

    start_workers(ready, start, NUM_WRITERS);

    for (auto& writer : writers) {
        writer.join();
    }

    TEST_ASSERT_EQUAL_UINT(0, failures.load());
    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_TRUE(store.is_aligned());

    TEST_ASSERT_EQUAL_UINT(
        TOTAL_RECORDS, store.record_count()
    );

    TEST_ASSERT_EQUAL_UINT(
        sizeof(RecordFileHeader)
            + TOTAL_RECORDS * sizeof(ClimateReading),
        store.file_size()
    );

    assert_all_records_present(store);
}

static void test_concurrent_batch_append() {
    auto store = make_climate_store();
    TEST_ASSERT_TRUE(store.create());

    std::atomic<std::size_t> ready{0};
    std::atomic<bool> start{false};
    std::atomic<std::size_t> failures{0};

    std::vector<std::thread> writers;

    for (std::size_t w = 0; w < NUM_WRITERS; ++w) {
        writers.emplace_back([&, w]() {
            ClimateReading batch[RECORDS_PER_WRITER];

            for (std::size_t i = 0;
                 i < RECORDS_PER_WRITER; ++i) {
                batch[i] = make_concurrent_reading(w, i);
            }

            wait_for_start(ready, start);

            if (!store.append(batch, RECORDS_PER_WRITER)) {
                ++failures;
            }
        });
    }

    start_workers(ready, start, NUM_WRITERS);

    for (auto& writer : writers) {
        writer.join();
    }
    TEST_ASSERT_EQUAL_UINT(0, failures.load());

    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_TRUE(store.is_aligned());
    TEST_ASSERT_EQUAL_UINT(
        TOTAL_RECORDS, store.record_count()
    );

    assert_all_records_present(store);
    assert_batches_contiguous(store);
}

static void test_concurrent_read() {
    auto store = make_climate_store();
    TEST_ASSERT_TRUE(store.create());
    populate_concurrent_store(store);

    std::atomic<std::size_t> ready{0};
    std::atomic<bool> start{false};
    std::atomic<std::size_t> failures{0};

    std::vector<std::thread> readers;

    for (std::size_t r = 0; r < NUM_READERS; ++r) {
        readers.emplace_back([&, r]() {
            ClimateReading batch[READ_BATCH_SIZE];

            wait_for_start(ready, start);

            for (std::size_t i = 0; i < READ_ITERATIONS; ++i) {
                const std::size_t index =
                    (r * RECORDS_PER_WRITER + i)
                    % (TOTAL_RECORDS - READ_BATCH_SIZE + 1);

                const auto count =
                    store.read(index, batch, READ_BATCH_SIZE);

                if (count != READ_BATCH_SIZE) {
                    ++failures;
                    continue;
                }

                for (std::size_t j = 0; j < READ_BATCH_SIZE; ++j) {
                    if (!reading_matches(batch[j], index + j)) {
                        ++failures;
                    }
                }
            }
        });
    }

    start_workers(ready, start, NUM_READERS);

    for (auto& reader : readers) {
        reader.join();
    }

    TEST_ASSERT_EQUAL_UINT(0, failures.load());
    TEST_ASSERT_EQUAL_UINT(TOTAL_RECORDS, store.record_count());
    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_TRUE(store.is_aligned());

    assert_all_records_present(store);
}

static void test_concurrent_read_and_append() {
    auto store = make_climate_store();
    TEST_ASSERT_TRUE(store.create());

    // Seed the file with the first 100 records.
    for (std::size_t i = 0; i < RECORDS_PER_WRITER; ++i) {
        TEST_ASSERT_TRUE(
            store.append(make_concurrent_reading(0, i))
        );
    }

    std::atomic<std::size_t> ready{0};
    std::atomic<bool> start{false};
    std::atomic<std::size_t> failures{0};

    std::thread writer([&]() {
        wait_for_start(ready, start);

        for (std::size_t i = RECORDS_PER_WRITER;
             i < TOTAL_RECORDS; ++i) {

            const auto reading = make_concurrent_reading(
                i / RECORDS_PER_WRITER,
                i % RECORDS_PER_WRITER
            );

            if (!store.append(reading)) {
                ++failures;
            }

            std::this_thread::yield();
        }
    });

    std::vector<std::thread> readers;

    for (std::size_t r = 0; r < NUM_READERS; ++r) {
        readers.emplace_back([&, r]() {
            ClimateReading batch[READ_BATCH_SIZE];

            wait_for_start(ready, start);

            for (std::size_t i = 0; i < READ_ITERATIONS; ++i) {
                const auto available = store.record_count();

                if (available < READ_BATCH_SIZE) {
                    ++failures;
                    continue;
                }

                const std::size_t index =
                    (r * READ_ITERATIONS + i)
                    % (available - READ_BATCH_SIZE + 1);

                const auto count =
                    store.read(index, batch, READ_BATCH_SIZE);

                if (count != READ_BATCH_SIZE) {
                    ++failures;
                    continue;
                }

                for (std::size_t j = 0; j < READ_BATCH_SIZE; ++j) {
                    if (!reading_matches(batch[j], index + j)) {
                        ++failures;
                    }
                }

                std::this_thread::yield();
            }
        });
    }

    start_workers(ready, start, NUM_READERS + 1);

    writer.join();

    for (auto& reader : readers) {
        reader.join();
    }

    TEST_ASSERT_EQUAL_UINT(0, failures.load());
    TEST_ASSERT_EQUAL_UINT(TOTAL_RECORDS, store.record_count());
    TEST_ASSERT_TRUE(store.is_header_valid());
    TEST_ASSERT_TRUE(store.is_aligned());

    assert_all_records_present(store);
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

void run_concurrent_tests() {
    // append
    RUN_TEST(test_concurrent_append);
    RUN_TEST(test_concurrent_batch_append);

    // read
    RUN_TEST(test_concurrent_read);
    RUN_TEST(test_concurrent_read_and_append);
}
