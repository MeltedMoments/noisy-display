// test_logger.cpp

#include <unity.h>

#include "utilities/component_log_levels.h"

static ComponentLogLevels components;

static constexpr char CLIMATE_TAG[] = "Climate";
static constexpr char STORAGE_TAG[] = "Storage";
static constexpr char WIFI_TAG[] = "WiFi";

static constexpr char VALID_TAG[] = "Climate";
static constexpr char EMPTY_TAG[] = "";
static constexpr char MAX_LENGTH_TAG[] =
    "123456789012345678901234";
static constexpr char TOO_LONG_TAG[] =
    "1234567890123456789012345";


void setUp() {
    components.clear();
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
// Valid tag boundary tests
// --------------------------------------------------
void test_single_character_tag() {
    TEST_ASSERT_TRUE(
        components.put("A", LogLevel::DEBUG)
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(components.get("A", level));
    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);
    TEST_ASSERT_EQUAL(1, components.size());
}

void test_max_length_tag() {
    TEST_ASSERT_TRUE(
        components.put(MAX_LENGTH_TAG, LogLevel::DEBUG)
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(
        components.get(MAX_LENGTH_TAG, level)
    );

    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);
    TEST_ASSERT_EQUAL(1, components.size());

    TEST_ASSERT_TRUE(
        components.remove(MAX_LENGTH_TAG)
    );

    TEST_ASSERT_TRUE(components.is_empty());
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    // defaults, init state
    RUN_TEST(test_update_component_override);
    RUN_TEST(test_component_levels_are_independent);

    // tags
    RUN_TEST(test_single_character_tag);
    RUN_TEST(test_max_length_tag);
    
    return UNITY_END();
}
