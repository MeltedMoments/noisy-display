// test_logger.cpp

#include <unity.h>
#include <cstddef>
#include <cstdio>

#include "utilities/component_log_levels.h"

static constexpr LogLevel LOG_LEVELS[] = {
    LogLevel::NONE,
    LogLevel::ERROR,
    LogLevel::WARNING,
    LogLevel::INFO,
    LogLevel::DEBUG,
    LogLevel::VERBOSE,
    LogLevel::TRACE
};

// Component-specific testing
static constexpr char CLIMATE_TAG[] = "Climate";
static constexpr char STORAGE_TAG[] = "Storage";
static constexpr char WIFI_TAG[] = "WiFi";

void setUp() {
    setup_logging();
}

void tearDown() {}

// --------------------------------
// Test helpers
// --------------------------------

// --------------------------------------------------
// Component-specific: basic configuration
// --------------------------------------------------
void test_unknown_component_inherits_default() {
    set_log_level(LogLevel::WARNING);

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(CLIMATE_TAG)
    );
}

void test_set_component_override() {
    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::DEBUG,
        get_log_level(CLIMATE_TAG)
    );

    // Application-wide level is unaffected
    TEST_ASSERT_EQUAL(
        DEFAULT_LOG_LEVEL,
        get_log_level()
    );
}

void test_update_component_override() {
    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::VERBOSE)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::VERBOSE,
        get_log_level(CLIMATE_TAG)
    );
}

void test_component_levels_are_independent() {
    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        set_log_level(STORAGE_TAG, LogLevel::TRACE)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::DEBUG,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::TRACE,
        get_log_level(STORAGE_TAG)
    );

    TEST_ASSERT_EQUAL(
        DEFAULT_LOG_LEVEL,
        get_log_level(WIFI_TAG)
    );
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    // defaults, init state
    RUN_TEST(test_update_component_override);
    RUN_TEST(test_component_levels_are_independent);

    
    return UNITY_END();
}
