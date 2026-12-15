// test_circular_buffer.cpp

#include <unity.h>
#include <cstddef>
#include <limits>
#include <stdio.h>

#include "utilities/circular_buffer.h"

void setUp() {}
void tearDown() {}

// --------------------------------
// Test helpers
// --------------------------------
static void assert_value(
    const CircularBuffer& buffer,
    std::size_t index,
    int expected
) {
    int actual = 0;

    TEST_ASSERT_TRUE(buffer.get(index, actual));
    TEST_ASSERT_EQUAL_INT(expected, actual);
}


static void fill_buffer(CircularBuffer& buffer) {
    for (int value = 10; value <= 50; value += 10) {
        buffer.push(value);
    }
}


static void print_buffer(CircularBuffer& buffer) {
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
    CircularBuffer buffer;

    TEST_ASSERT_EQUAL_UINT(0, buffer.size());
    TEST_ASSERT_EQUAL_UINT(5, buffer.capacity());
    TEST_ASSERT_TRUE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());
}

// --------------------------------------------------
// Push and retrieve
// --------------------------------------------------

void test_push_single_value() {
    CircularBuffer buffer;

    buffer.push(42);

    TEST_ASSERT_EQUAL_UINT(1, buffer.size());
    TEST_ASSERT_FALSE(buffer.empty());
    TEST_ASSERT_FALSE(buffer.full());

    assert_value(buffer, 0, 42);
}


void test_push_multiple_values() {
    CircularBuffer buffer;

    buffer.push(10);
    buffer.push(20);
    buffer.push(30);

    TEST_ASSERT_EQUAL_UINT(3, buffer.size());

    assert_value(buffer, 0, 10);
    assert_value(buffer, 1, 20);
    assert_value(buffer, 2, 30);
}


void test_read_does_not_remove_value() {
    CircularBuffer buffer;

    buffer.push(42);

    assert_value(buffer, 0, 42);
    assert_value(buffer, 0, 42);

    TEST_ASSERT_EQUAL_UINT(1, buffer.size());
}


void test_zero_and_negative_values() {
    CircularBuffer buffer;

    buffer.push(0);
    buffer.push(-42);

    assert_value(buffer, 0, 0);
    assert_value(buffer, 1, -42);
}


// --------------------------------------------------
// Capacity and overwriting
// --------------------------------------------------

void test_fill_to_capacity() {
    CircularBuffer buffer;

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
    CircularBuffer buffer;

    fill_buffer(buffer);
    print_buffer(buffer);
    
    buffer.push(60);
    print_buffer(buffer);

    TEST_ASSERT_EQUAL_UINT(5, buffer.size());
    TEST_ASSERT_TRUE(buffer.full());

    assert_value(buffer, 0, 20);
    assert_value(buffer, 1, 30);
    assert_value(buffer, 2, 40);
    assert_value(buffer, 3, 50);
    assert_value(buffer, 4, 60);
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
    // RUN_TEST(test_multiple_wraparounds);

    // RUN_TEST(test_get_from_empty_buffer);
    // RUN_TEST(test_get_invalid_index_partially_full);
    // RUN_TEST(test_get_invalid_index_full);
    // RUN_TEST(test_get_extreme_index);
    // RUN_TEST(test_failed_get_preserves_output_value);

    // RUN_TEST(test_clear_empty_buffer);
    // RUN_TEST(test_clear_partially_full_buffer);
    // RUN_TEST(test_clear_full_buffer);
    // RUN_TEST(test_reuse_after_clear_and_wraparound);

    // RUN_TEST(test_independent_buffers);

    return UNITY_END();
}
