// test_logger.cpp

#include <unity.h>
// #include <cstddef>
// #include <cstdint>
// #include <limits>
// #include <stdio.h>
// #include <string>

#include "utilities/logger.h"

void setUp() {
    setup_logging();
}
void tearDown() {}

// --------------------------------
// Test helpers
// --------------------------------


// --------------------------------
// Initial state
// --------------------------------

void test_default_log_level() {
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(LogLevel::INFO),
        static_cast<int>(get_log_level())
    );
}

void test_setup_with_explicit_level() {
    setup_logging(LogLevel::VERBOSE);

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(LogLevel::VERBOSE),
        static_cast<int>(get_log_level())
    );
}

// --------------------------------
// Changing state
// --------------------------------
void test_set_log_level() {
    set_log_level(LogLevel::DEBUG);

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(LogLevel::DEBUG),
        static_cast<int>(get_log_level())
    );
}

// --------------------------------
// Level filtering
// --------------------------------
void test_info_level_filtering() {
    set_log_level(LogLevel::INFO);

    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::ERROR));
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::WARNING));
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::INFO));

    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::DEBUG));
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::VERBOSE));
}

void test_none_disables_all_logging() {
    set_log_level(LogLevel::NONE);

    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::ERROR));
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::WARNING));
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::INFO));
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::DEBUG));
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::VERBOSE));
}

void test_verbose_enables_all_levels() {
    set_log_level(LogLevel::VERBOSE);

    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::ERROR));
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::WARNING));
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::INFO));
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::DEBUG));
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::VERBOSE));
}

void test_none_message_is_never_enabled() {
    set_log_level(LogLevel::VERBOSE);

    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::NONE));
}


void test_runtime_level_change() {
    set_log_level(LogLevel::INFO);
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::DEBUG));

    set_log_level(LogLevel::DEBUG);
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::DEBUG));

    set_log_level(LogLevel::WARNING);
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::DEBUG));
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_default_log_level);
    RUN_TEST(test_setup_with_explicit_level);
    RUN_TEST(test_set_log_level);
    RUN_TEST(test_info_level_filtering);
    RUN_TEST(test_none_disables_all_logging);
    RUN_TEST(test_verbose_enables_all_levels);
    RUN_TEST(test_verbose_enables_all_levels);
    RUN_TEST(test_none_message_is_never_enabled);
    RUN_TEST(test_runtime_level_change);

    return UNITY_END();
}
