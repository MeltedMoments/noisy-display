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

// --------------------------------
//
// --------------------------------

// --------------------------------------------------
// 
// --------------------------------------------------

// --------------------------------------------------
// Test runner
// --------------------------------------------------
int main() {
    UNITY_BEGIN();

    // basic tests
    RUN_TEST(test_plain_message);
    RUN_TEST(test_formatted_message);
    
    return UNITY_END();
}
