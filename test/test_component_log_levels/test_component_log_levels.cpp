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
// Filtering tests
// --------------------------------------------------
void test_component_override_increases_verbosity() {
    set_log_level(LogLevel::WARNING);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        is_log_enabled(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_FALSE(
        is_log_enabled(CLIMATE_TAG, LogLevel::VERBOSE)
    );

    TEST_ASSERT_FALSE(
        is_log_enabled(STORAGE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_FALSE(
        is_log_enabled(LogLevel::DEBUG)
    );
}

void test_component_override_decreases_verbosity() {
    set_log_level(LogLevel::DEBUG);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::WARNING)
    );

    TEST_ASSERT_TRUE(
        is_log_enabled(CLIMATE_TAG, LogLevel::WARNING)
    );

    TEST_ASSERT_FALSE(
        is_log_enabled(CLIMATE_TAG, LogLevel::INFO)
    );

    TEST_ASSERT_TRUE(
        is_log_enabled(STORAGE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        is_log_enabled(LogLevel::DEBUG)
    );
}

void test_component_override_none() {
    set_log_level(LogLevel::TRACE);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::NONE)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::NONE,
        get_log_level(CLIMATE_TAG)
    );

    for (LogLevel level : LOG_LEVELS) {
        TEST_ASSERT_FALSE(
            is_log_enabled(CLIMATE_TAG, level)
        );
    }

    // Other components are unaffected
    TEST_ASSERT_TRUE(
        is_log_enabled(STORAGE_TAG, LogLevel::TRACE)
    );
}

void test_component_none_message_never_enabled() {
    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_FALSE(
        is_log_enabled(CLIMATE_TAG, LogLevel::NONE)
    );
}
// --------------------------------------------------
// Component-specific: lifecycle tests
// --------------------------------------------------
void test_change_default_preserves_overrides() {
    set_log_level(LogLevel::INFO);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        set_log_level(STORAGE_TAG, LogLevel::NONE)
    );

    set_log_level(LogLevel::WARNING);

    TEST_ASSERT_EQUAL(
        LogLevel::DEBUG,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::NONE,
        get_log_level(STORAGE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(WIFI_TAG)
    );
}

void test_reset_component_override() {
    set_log_level(LogLevel::INFO);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        set_log_level(STORAGE_TAG, LogLevel::TRACE)
    );

    TEST_ASSERT_TRUE(
        reset_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::INFO,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::TRACE,
        get_log_level(STORAGE_TAG)
    );

    // Confirm inheritance rather than a copied default
    set_log_level(LogLevel::WARNING);

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(CLIMATE_TAG)
    );
}

void test_reset_all_component_overrides() {
    set_log_level(LogLevel::WARNING);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        set_log_level(STORAGE_TAG, LogLevel::TRACE)
    );

    TEST_ASSERT_TRUE(
        set_log_level(WIFI_TAG, LogLevel::NONE)
    );

    reset_component_log_levels();

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(STORAGE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(WIFI_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level()
    );
}

void test_setup_logging_clears_overrides() {
    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        set_log_level(STORAGE_TAG, LogLevel::NONE)
    );

    setup_logging(LogLevel::ERROR);

    TEST_ASSERT_EQUAL(
        LogLevel::ERROR,
        get_log_level()
    );

    TEST_ASSERT_EQUAL(
        LogLevel::ERROR,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::ERROR,
        get_log_level(STORAGE_TAG)
    );
}

// --------------------------------------------------
// Edge cases
// --------------------------------------------------
void test_override_equal_to_default_is_preserved() {
    set_log_level(LogLevel::INFO);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::INFO)
    );

    set_log_level(LogLevel::WARNING);

    TEST_ASSERT_EQUAL(
        LogLevel::INFO,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(STORAGE_TAG)
    );
}

void test_reset_nonexistent_override() {
    TEST_ASSERT_TRUE(
        set_log_level(STORAGE_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_FALSE(
        reset_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        DEFAULT_LOG_LEVEL,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::DEBUG,
        get_log_level(STORAGE_TAG)
    );
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_unknown_component_inherits_default);
    RUN_TEST(test_set_component_override);
    RUN_TEST(test_update_component_override);
    RUN_TEST(test_component_levels_are_independent);

    // filtering
    RUN_TEST(test_component_override_increases_verbosity);
    RUN_TEST(test_component_override_decreases_verbosity);
    RUN_TEST(test_component_override_none);
    RUN_TEST(test_component_none_message_never_enabled);

    // lifecycle
    RUN_TEST(test_change_default_preserves_overrides);
    RUN_TEST(test_reset_component_override);
    RUN_TEST(test_reset_all_component_overrides);
    RUN_TEST(test_setup_logging_clears_overrides);
    
    // Edge cases
    RUN_TEST(test_override_equal_to_default_is_preserved);
    RUN_TEST(test_reset_nonexistent_override);
    
    return UNITY_END();
}
