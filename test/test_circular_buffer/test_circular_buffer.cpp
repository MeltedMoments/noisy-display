// test_circular_buffer.cpp

#include <unity.h>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdio.h>
#include <string>

#include "utilities/circular_buffer.h"

void setUp() {}
void tearDown() {}

// --------------------------------
// Test helpers
// --------------------------------
template <typename T, std::size_t Capacity>
static void assert_value(
    const CircularBuffer<T, Capacity>& buffer,
    std::size_t index,
    const T& expected
) {
    T actual {};

    TEST_ASSERT_TRUE(buffer.get(index, actual));
    TEST_ASSERT_EQUAL_INT(expected, actual);
}


template <std::size_t Capacity>
static void fill_buffer(CircularBuffer<int, Capacity>& buffer) {
    int value = 10;
    for (std::size_t i=0; i < buffer.capacity(); i++) {
        buffer.push(value);
        value += 10;
    }
}


static void print_buffer(CircularBuffer<int, 5>& buffer) {
    int actual = 0;
    for (int i=0; i < buffer.capacity(); i++) {
        buffer.get(i, actual);
        printf("[%d]: %d\n", i, actual);
    }
}

// --------------------------------
// Initial state
// --------------------------------

void test_initial_state() {
    CircularBuffer<int, 5> buffer;

    TEST_ASSERT_EQUAL_UINT(0, buffer.size());
    TEST_ASSERT_EQUAL_UINT(5, buffer.capacity());
    TEST_ASSERT_TRUE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());
}

// --------------------------------------------------
// Push and retrieve
// --------------------------------------------------

void test_push_single_value() {
    CircularBuffer<int, 5> buffer;

    buffer.push(42);

    TEST_ASSERT_EQUAL_UINT(1, buffer.size());
    TEST_ASSERT_FALSE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());

    assert_value(buffer, 0, 42);
}


void test_push_multiple_values() {
    CircularBuffer<int, 5> buffer;

    buffer.push(10);
    buffer.push(20);
    buffer.push(30);

    TEST_ASSERT_EQUAL_UINT(3, buffer.size());

    assert_value(buffer, 0, 10);
    assert_value(buffer, 1, 20);
    assert_value(buffer, 2, 30);
}


void test_read_does_not_remove_value() {
    CircularBuffer<int, 5> buffer;

    buffer.push(42);

    assert_value(buffer, 0, 42);
    assert_value(buffer, 0, 42);

    TEST_ASSERT_EQUAL_UINT(1, buffer.size());
}


void test_zero_and_negative_values() {
    CircularBuffer<int, 5> buffer;

    buffer.push(0);
    buffer.push(-42);

    assert_value(buffer, 0, 0);
    assert_value(buffer, 1, -42);
}


// --------------------------------------------------
// Capacity and overwriting
// --------------------------------------------------

void test_fill_to_capacity() {
    CircularBuffer<int, 5> buffer;

    fill_buffer(buffer);

    TEST_ASSERT_EQUAL_UINT(5, buffer.size());
    TEST_ASSERT_EQUAL_UINT(5, buffer.capacity());
    TEST_ASSERT_TRUE(buffer.full());
    TEST_ASSERT_FALSE(buffer.empty());

    assert_value(buffer, 0, 10);
    assert_value(buffer, 1, 20);
    assert_value(buffer, 2, 30);
    assert_value(buffer, 3, 40);
    assert_value(buffer, 4, 50);
}


void test_overwrite_oldest_value() {
    CircularBuffer<int, 5> buffer;

    fill_buffer(buffer);
    // print_buffer(buffer);
    
    buffer.push(60);
    // print_buffer(buffer);

    TEST_ASSERT_EQUAL_UINT(5, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    assert_value(buffer, 0, 20);
    assert_value(buffer, 1, 30);
    assert_value(buffer, 2, 40);
    assert_value(buffer, 3, 50);
    assert_value(buffer, 4, 60);
}


void test_multiple_wraparounds() {
    CircularBuffer<int, 5> buffer;

    for (int value = 1; value <= 17; ++value) {
        buffer.push(value);
    }

    TEST_ASSERT_EQUAL_UINT(5, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    assert_value(buffer, 0, 13);
    assert_value(buffer, 1, 14);
    assert_value(buffer, 2, 15);
    assert_value(buffer, 3, 16);
    assert_value(buffer, 4, 17);
}


// --------------------------------------------------
// Invalid indices
// --------------------------------------------------

void test_get_from_empty_buffer() {
    CircularBuffer<int, 5> buffer;
    int value = 0;

    TEST_ASSERT_FALSE(buffer.get(0, value));
}


void test_get_invalid_index_partially_full() {
    CircularBuffer<int, 5> buffer;
    int value = 0;

    buffer.push(10);
    buffer.push(20);

    TEST_ASSERT_FALSE(buffer.get(2, value));
    TEST_ASSERT_FALSE(buffer.get(4, value));
}


void test_get_invalid_index_full() {
    CircularBuffer<int, 5> buffer;
    int value = 0;

    fill_buffer(buffer);

    TEST_ASSERT_FALSE(buffer.get(5, value));
    TEST_ASSERT_FALSE(buffer.get(100, value));
}


void test_get_extreme_index() {
    CircularBuffer<int, 5> buffer;
    int value = 0;

    fill_buffer(buffer);

    TEST_ASSERT_FALSE(
        buffer.get(
            std::numeric_limits<std::size_t>::max(),
            value
        )
    );
}


void test_failed_get_preserves_output_value() {
    CircularBuffer<int, 5> buffer;
    int value = 99;

    buffer.push(10);

    TEST_ASSERT_FALSE(buffer.get(1, value));
    TEST_ASSERT_EQUAL_INT(99, value);
}

// --------------------------------------------------
// Clear and reuse
// --------------------------------------------------

void test_clear_empty_buffer() {
    CircularBuffer<int, 5> buffer;

    buffer.clear();

    TEST_ASSERT_EQUAL_UINT(0, buffer.size());
    TEST_ASSERT_TRUE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());
}


void test_clear_partially_full_buffer() {
    CircularBuffer<int, 5> buffer;
    int value = 0;

    buffer.push(10);
    buffer.push(20);

    buffer.clear();

    TEST_ASSERT_EQUAL_UINT(0, buffer.size());
    TEST_ASSERT_TRUE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());
    TEST_ASSERT_FALSE(buffer.get(0, value));
}


void test_clear_full_buffer() {
    CircularBuffer<int, 5> buffer;

    fill_buffer(buffer);

    buffer.clear();

    TEST_ASSERT_EQUAL_UINT(0, buffer.size());
    TEST_ASSERT_EQUAL_UINT(5, buffer.capacity());
    TEST_ASSERT_TRUE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());
}


void test_reuse_after_clear_and_wraparound() {
    CircularBuffer<int, 5> buffer;

    fill_buffer(buffer);
    buffer.push(60);
    buffer.push(70);

    buffer.clear();

    buffer.push(100);
    buffer.push(200);

    TEST_ASSERT_EQUAL_UINT(2, buffer.size());

    assert_value(buffer, 0, 100);
    assert_value(buffer, 1, 200);

    buffer.push(300);
    buffer.push(400);
    buffer.push(500);
    buffer.push(600);

    TEST_ASSERT_TRUE(buffer.full());

    assert_value(buffer, 0, 200);
    assert_value(buffer, 1, 300);
    assert_value(buffer, 2, 400);
    assert_value(buffer, 3, 500);
    assert_value(buffer, 4, 600);
}


// --------------------------------------------------
// Instance independence
// --------------------------------------------------

void test_independent_buffers() {
    CircularBuffer<int, 5> first;
    CircularBuffer<int, 5> second;

    first.push(10);
    second.push(20);
    second.push(30);

    TEST_ASSERT_EQUAL_UINT(1, first.size());
    TEST_ASSERT_EQUAL_UINT(2, second.size());

    assert_value(first, 0, 10);
    assert_value(second, 0, 20);
    assert_value(second, 1, 30);
}


// --------------------------------------------------
// Different capacities
// --------------------------------------------------

void test_capacity_one() {
    CircularBuffer<int, 1> buffer;

    TEST_ASSERT_EQUAL_UINT(1, buffer.capacity());
    TEST_ASSERT_TRUE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());

    buffer.push(42);

    TEST_ASSERT_EQUAL_UINT(1, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());
    TEST_ASSERT_FALSE(buffer.empty());

    assert_value(buffer, 0, 42);
}


void test_capacity_one_overwrite() {
    CircularBuffer<int, 1> buffer;

    buffer.push(10);
    buffer.push(20);
    buffer.push(30);

    TEST_ASSERT_EQUAL_UINT(1, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    assert_value(buffer, 0, 30);

    int value = 0;
    TEST_ASSERT_FALSE(buffer.get(1, value));
}


void test_capacity_one_clear_and_reuse() {
    CircularBuffer<int, 1> buffer;

    buffer.push(10);
    buffer.push(20);
    buffer.clear();

    TEST_ASSERT_TRUE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());

    buffer.push(30);

    TEST_ASSERT_TRUE(buffer.full());
    assert_value(buffer, 0, 30);
}


void test_capacity_two_wraparound() {
    CircularBuffer<int, 2> buffer;

    for (int i = 1; i <= 7; ++i) {
        buffer.push(i);
    }

    TEST_ASSERT_EQUAL_UINT(2, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    assert_value(buffer, 0, 6);
    assert_value(buffer, 1, 7);
}


void test_large_capacity_wraparound() {
    CircularBuffer<int, 100> buffer;

    for (int i = 1; i <= 350; ++i) {
        buffer.push(i);
    }

    TEST_ASSERT_EQUAL_UINT(100, buffer.capacity());
    TEST_ASSERT_EQUAL_UINT(100, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    for (std::size_t i = 0; i < 100; ++i) {
        assert_value(buffer, i, 251 + static_cast<int>(i));
    }
}


// --------------------------------------------------
// Different primitive types
// --------------------------------------------------

void test_float_values() {
    CircularBuffer<float, 3> buffer;

    buffer.push(20.5f);
    buffer.push(21.3f);
    buffer.push(-5.2f);
    buffer.push(18.7f);

    TEST_ASSERT_EQUAL_UINT(3, buffer.size());

    float value = 0.0f;

    TEST_ASSERT_TRUE(buffer.get(0, value));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 21.3f, value);

    TEST_ASSERT_TRUE(buffer.get(1, value));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -5.2f, value);

    TEST_ASSERT_TRUE(buffer.get(2, value));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 18.7f, value);
}


void test_bool_values() {
    CircularBuffer<bool, 3> buffer;

    buffer.push(true);
    buffer.push(false);
    buffer.push(true);
    buffer.push(false);

    TEST_ASSERT_EQUAL_UINT(3, buffer.size());

    assert_value(buffer, 0, false);
    assert_value(buffer, 1, true);
    assert_value(buffer, 2, false);
}


// --------------------------------------------------
// Struct storage
// --------------------------------------------------

struct TestSample {
    std::uint32_t timestamp;
    float temperature;
    float humidity;
};

static void assert_sample(
    const TestSample& expected,
    const TestSample& actual
) {
    TEST_ASSERT_EQUAL_UINT32(
        expected.timestamp, actual.timestamp
    );

    TEST_ASSERT_FLOAT_WITHIN(
        0.0001f, expected.temperature, actual.temperature
    );

    TEST_ASSERT_FLOAT_WITHIN(
        0.0001f, expected.humidity, actual.humidity
    );
}


void test_struct_storage() {
    CircularBuffer<TestSample, 3> buffer;

    const TestSample sample{1000, 21.5f, 52.3f};

    buffer.push(sample);

    TestSample actual{};

    TEST_ASSERT_EQUAL_UINT(1, buffer.size());
    TEST_ASSERT_TRUE(buffer.get(0, actual));

    assert_sample(sample, actual);
}


void test_struct_overwrite() {
    CircularBuffer<TestSample, 3> buffer;

    const TestSample samples[] = {
        {1000, 20.0f, 50.0f},
        {1015, 20.5f, 51.0f},
        {1030, 21.0f, 52.0f},
        {1045, 21.5f, 53.0f}
    };

    for (const auto& sample : samples) {
        buffer.push(sample);
    }

    TEST_ASSERT_EQUAL_UINT(3, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    for (std::size_t i = 0; i < 3; ++i) {
        TestSample actual{};

        TEST_ASSERT_TRUE(buffer.get(i, actual));
        assert_sample(samples[i + 1], actual);
    }
}


void test_struct_copy_semantics() {
    CircularBuffer<TestSample, 3> buffer;

    TestSample sample{1000, 21.5f, 52.3f};
    const TestSample original = sample;

    buffer.push(sample);

    // Modify the original after pushing.
    sample.timestamp = 2000;
    sample.temperature = 99.0f;
    sample.humidity = 0.0f;

    TestSample actual{};

    TEST_ASSERT_TRUE(buffer.get(0, actual));
    assert_sample(original, actual);

    // Modify the retrieved copy.
    actual.temperature = -10.0f;

    // The stored value should remain unchanged.
    TEST_ASSERT_TRUE(buffer.get(0, actual));
    assert_sample(original, actual);
}


void test_string_overwrite() {
    CircularBuffer<std::string, 3> buffer;

    buffer.push("first");
    buffer.push("second");
    buffer.push("third");
    buffer.push("fourth");

    TEST_ASSERT_EQUAL_UINT(3, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    std::string actual;

    TEST_ASSERT_TRUE(buffer.get(0, actual));
    TEST_ASSERT_EQUAL_STRING("second", actual.c_str());

    TEST_ASSERT_TRUE(buffer.get(1, actual));
    TEST_ASSERT_EQUAL_STRING("third", actual.c_str());

    TEST_ASSERT_TRUE(buffer.get(2, actual));
    TEST_ASSERT_EQUAL_STRING("fourth", actual.c_str());
}
// --------------------------------------------------
// Non-trivial object storage
// --------------------------------------------------

void test_string_storage() {
    CircularBuffer<std::string, 3> buffer;

    buffer.push("Amsterdam");
    buffer.push("Canberra");

    TEST_ASSERT_EQUAL_UINT(2, buffer.size());

    std::string actual;

    TEST_ASSERT_TRUE(buffer.get(0, actual));
    TEST_ASSERT_EQUAL_STRING("Amsterdam", actual.c_str());

    TEST_ASSERT_TRUE(buffer.get(1, actual));
    TEST_ASSERT_EQUAL_STRING("Canberra", actual.c_str());
}


void test_different_template_instances() {
    CircularBuffer<int, 2> small;
    CircularBuffer<int, 5> large;
    CircularBuffer<float, 3> floats;

    small.push(10);
    small.push(20);
    small.push(30);

    large.push(100);

    floats.push(21.5f);

    TEST_ASSERT_EQUAL_UINT(2, small.size());
    TEST_ASSERT_EQUAL_UINT(1, large.size());
    TEST_ASSERT_EQUAL_UINT(1, floats.size());

    TEST_ASSERT_EQUAL_UINT(2, small.capacity());
    TEST_ASSERT_EQUAL_UINT(5, large.capacity());
    TEST_ASSERT_EQUAL_UINT(3, floats.capacity());

    assert_value(small, 0, 20);
    assert_value(small, 1, 30);
    assert_value(large, 0, 100);

    float value = 0.0f;

    TEST_ASSERT_TRUE(floats.get(0, value));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 21.5f, value);
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_initial_state);

    RUN_TEST(test_push_single_value);
    RUN_TEST(test_push_multiple_values);
    RUN_TEST(test_read_does_not_remove_value);
    RUN_TEST(test_zero_and_negative_values);

    RUN_TEST(test_fill_to_capacity);
    RUN_TEST(test_overwrite_oldest_value);
    RUN_TEST(test_multiple_wraparounds);

    RUN_TEST(test_get_from_empty_buffer);
    RUN_TEST(test_get_invalid_index_partially_full);
    RUN_TEST(test_get_invalid_index_full);
    RUN_TEST(test_get_extreme_index);
    RUN_TEST(test_failed_get_preserves_output_value);

    RUN_TEST(test_clear_empty_buffer);
    RUN_TEST(test_clear_partially_full_buffer);
    RUN_TEST(test_clear_full_buffer);
    RUN_TEST(test_reuse_after_clear_and_wraparound);

    RUN_TEST(test_independent_buffers);

    RUN_TEST(test_capacity_one);
    RUN_TEST(test_capacity_one_overwrite);
    RUN_TEST(test_capacity_one_clear_and_reuse);
    RUN_TEST(test_capacity_two_wraparound);
    RUN_TEST(test_large_capacity_wraparound);

    RUN_TEST(test_float_values);
    RUN_TEST(test_bool_values);
    
    RUN_TEST(test_struct_storage);
    RUN_TEST(test_struct_overwrite);
    RUN_TEST(test_struct_copy_semantics);

    RUN_TEST(test_string_storage);
    RUN_TEST(test_string_overwrite);

    RUN_TEST(test_different_template_instances);

    return UNITY_END();
}
