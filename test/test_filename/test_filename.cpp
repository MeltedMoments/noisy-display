// test_filename.cpp

#include <unity.h>
#include "utilities/filename.h"

void setUp() {
}

void tearDown() {}

// --------------------------------
// Test helpers
// --------------------------------

// --------------------------------
// Basic tests
// --------------------------------
void test_filename_without_path() {
    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("weather.cpp")
    );
}

void test_relative_path() {
    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("src/weather.cpp")
    );
}

void test_nested_relative_path() {
    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("src/services/weather.cpp")
    );
}

void test_absolute_path() {
    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("/home/project/src/weather.cpp")
    );
}

void test_windows_path() {
    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("C:\\project\\src\\weather.cpp")
    );
}

void test_mixed_separators() {
    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("C:\\project/src\\weather.cpp")
    );

    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("C:\\project\\src/weather.cpp")
    );
}

// --------------------------------
// 
// --------------------------------

// --------------------------------------------------
// Test runner
// --------------------------------------------------
int main() {
    UNITY_BEGIN();

    // basic tests
    RUN_TEST(test_filename_without_path);
    RUN_TEST(test_relative_path);
    RUN_TEST(test_nested_relative_path);
    RUN_TEST(test_absolute_path);
    RUN_TEST(test_windows_path);
    RUN_TEST(test_mixed_separators);
    
    return UNITY_END();
}
