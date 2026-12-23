// test_log_format.cpp

#include <unity.h>
#include <cstdarg>
#include <cstring>
#include "utilities/log_format.h"

void setUp() {
}

void tearDown() {}

// --------------------------------
// Test helpers
// --------------------------------
static void format_message(
    char* buffer,
    std::size_t capacity,
    const char* format,
    ...
) {
    va_list args;
    va_start(args, format);
    format_log_message(buffer, capacity, format, args);
    va_end(args);
}
// --------------------------------
// Normal formatting tests
// --------------------------------
void test_plain_message() {
    char buffer[256];

    format_message(buffer, sizeof(buffer), "Hello");

    TEST_ASSERT_EQUAL_STRING("Hello", buffer);
}

void test_formatted_message() {
    char buffer[256];

    format_message(
        buffer, sizeof(buffer),
        "Temperature: %.2f", 21.567
    );

    TEST_ASSERT_EQUAL_STRING("Temperature: 21.57", buffer);
}

void test_multiple_arguments() {
    char buffer[256];

    format_message(
        buffer, sizeof(buffer),
        "%s: %d samples", "Climate", 42
    );

    TEST_ASSERT_EQUAL_STRING("Climate: 42 samples", buffer);
}

void test_empty_message() {
    char buffer[256];

    format_message(buffer, sizeof(buffer), "%s", "");

    TEST_ASSERT_EQUAL_STRING("", buffer);
}

// --------------------------------
// Boundary tests
// --------------------------------
void test_message_just_below_capacity() {
    char buffer[20];

    format_message(
        buffer, sizeof(buffer),
        "123456789012345678"
    );

    TEST_ASSERT_EQUAL_STRING(
        "123456789012345678", buffer
    );
}

void test_message_exact_fit() {
    char buffer[20];

    format_message(
        buffer, sizeof(buffer),
        "1234567890123456789"
    );

    TEST_ASSERT_EQUAL_STRING(
        "1234567890123456789", buffer
    );
}

void test_message_one_character_too_long() {
    char buffer[20];

    format_message(
        buffer, sizeof(buffer),
        "12345678901234567890"
    );

    TEST_ASSERT_EQUAL_STRING(
        "12345...[truncated]", buffer
    );
}

void test_message_far_too_long() {
    char buffer[20];

    format_message(
        buffer, sizeof(buffer),
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
    );

    TEST_ASSERT_EQUAL_STRING(
        "ABCDE...[truncated]", buffer
    );
}
// --------------------------------------------------
// Small buffer tests
// --------------------------------------------------

void test_buffer_fits_only_marker() {
    char buffer[15];

    format_message(
        buffer, sizeof(buffer),
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    );

    TEST_ASSERT_EQUAL_STRING(
        "...[truncated]", buffer
    );
}

void test_buffer_too_small_for_marker() {
    char buffer[5];

    format_message(
        buffer, sizeof(buffer),
        "ABCDEFGHIJ"
    );

    TEST_ASSERT_EQUAL_STRING("ABCD", buffer);
}

void test_single_byte_buffer() {
    char buffer[1] = {'X'};

    format_message(buffer, sizeof(buffer), "Hello");

    TEST_ASSERT_EQUAL_CHAR('\0', buffer[0]);
}

void test_zero_capacity() {
    char buffer[] = "unchanged";

    format_message(buffer, 0, "Hello");

    TEST_ASSERT_EQUAL_STRING("unchanged", buffer);
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------
int main() {
    UNITY_BEGIN();

    // basic tests
    RUN_TEST(test_plain_message);
    RUN_TEST(test_formatted_message);
    RUN_TEST(test_multiple_arguments);
    RUN_TEST(test_empty_message);
    
    // boundary tests
    RUN_TEST(test_message_just_below_capacity);
    RUN_TEST(test_message_exact_fit);
    RUN_TEST(test_message_one_character_too_long);
    RUN_TEST(test_message_far_too_long);

    // small buffer tests
    RUN_TEST(test_buffer_fits_only_marker);
    RUN_TEST(test_buffer_too_small_for_marker);
    RUN_TEST(test_single_byte_buffer);
    RUN_TEST(test_zero_capacity);
    
    
    return UNITY_END();
}
