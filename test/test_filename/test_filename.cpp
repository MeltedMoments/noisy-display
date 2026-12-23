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
// Edge cases
// --------------------------------
void test_empty_path() {
    TEST_ASSERT_EQUAL_STRING("", extract_filename(""));
}

void test_null_path() {
    TEST_ASSERT_NULL(extract_filename(nullptr));
}

void test_trailing_separator() {
    TEST_ASSERT_EQUAL_STRING(
        "",
        extract_filename("src/services/")
    );

    TEST_ASSERT_EQUAL_STRING(
        "",
        extract_filename("src\\services\\")
    );
}

void test_root_path() {
    TEST_ASSERT_EQUAL_STRING("", extract_filename("/"));
}

void test_filename_without_extension() {
    TEST_ASSERT_EQUAL_STRING(
        "Makefile",
        extract_filename("project/Makefile")
    );
}

void test_filename_with_spaces() {
    TEST_ASSERT_EQUAL_STRING(
        "my file.cpp",
        extract_filename("my project/src/my file.cpp")
    );
}

void test_repeated_separators() {
    TEST_ASSERT_EQUAL_STRING(
        "weather.cpp",
        extract_filename("src//services///weather.cpp")
    );
}

// --------------------------------------------------
// Pointer behaviour
// --------------------------------------------------
void test_returns_original_pointer_without_separator() {
    const char path[] = "weather.cpp";

    TEST_ASSERT_EQUAL_PTR(
        path,
        extract_filename(path)
    );
}

void test_returns_pointer_into_original_string() {
    const char path[] = "src/weather.cpp";

    TEST_ASSERT_EQUAL_PTR(
        path + 4,
        extract_filename(path)
    );
}

void test_original_string_unchanged() {
    char path[] = "src/weather.cpp";

    extract_filename(path);

    TEST_ASSERT_EQUAL_STRING("src/weather.cpp", path);
}

void test_empty_path_returns_original_pointer() {
    const char path[] = "";

    TEST_ASSERT_EQUAL_PTR(
        path,
        extract_filename(path)
    );
}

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

    // edge cases
    RUN_TEST(test_empty_path);
    RUN_TEST(test_null_path);
    RUN_TEST(test_trailing_separator);
    RUN_TEST(test_root_path);
    RUN_TEST(test_filename_without_extension);
    RUN_TEST(test_filename_with_spaces);
    RUN_TEST(test_repeated_separators);

    // pointer behaviour
    RUN_TEST(test_returns_original_pointer_without_separator);
    RUN_TEST(test_returns_pointer_into_original_string);
    RUN_TEST(test_original_string_unchanged);
    RUN_TEST(test_empty_path_returns_original_pointer);
    
    return UNITY_END();
}
