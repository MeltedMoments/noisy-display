// test_logger.cpp

#include <unity.h>
#include <cstddef>
#include <cstdio>

#include "utilities/logger.h"

static constexpr LogLevel LOG_LEVELS[] = {
    LogLevel::NONE,
    LogLevel::ERROR,
    LogLevel::WARNING,
    LogLevel::INFO,
    LogLevel::DEBUG,
    LogLevel::VERBOSE,
    LogLevel::TRACE
};

static constexpr const char* LOG_LEVEL_NAMES[] = {
    "NONE",
    "ERROR",
    "WARNING",
    "INFO",
    "DEBUG",
    "VERBOSE",
    "TRACE"
};

static constexpr bool FILTERING_MATRIX[][7] = {
    // NONE   ERROR  WARN   INFO   DEBUG  VERB   TRACE
    { false, false, false, false, false, false, false }, // NONE
    { false, true,  false, false, false, false, false }, // ERROR
    { false, true,  true,  false, false, false, false }, // WARNING
    { false, true,  true,  true,  false, false, false }, // INFO
    { false, true,  true,  true,  true,  false, false }, // DEBUG
    { false, true,  true,  true,  true,  true,  false }, // VERBOSE
    { false, true,  true,  true,  true,  true,  true  }  // TRACE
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
static void assert_filtering_for_level(std::size_t row) {
    set_log_level(LOG_LEVELS[row]);

    for (std::size_t col = 0;
         col < sizeof(LOG_LEVELS) / sizeof(LOG_LEVELS[0]);
         ++col) {

        char message[100];

        snprintf(
            message,
            sizeof(message),
            "Configured level: %s, message level: %s",
            LOG_LEVEL_NAMES[row],
            LOG_LEVEL_NAMES[col]
        );

        TEST_ASSERT_EQUAL_MESSAGE(
            FILTERING_MATRIX[row][col],
            is_log_enabled(LOG_LEVELS[col]),
            message
        );
    }
}

static void assert_invalid_tag_uses_default(const char* tag) {
    set_log_level(LogLevel::INFO);

    TEST_ASSERT_TRUE(
        set_log_level(CLIMATE_TAG, LogLevel::TRACE)
    );

    TEST_ASSERT_FALSE(
        set_log_level(tag, LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::INFO,
        get_log_level(tag)
    );

    TEST_ASSERT_FALSE(
        reset_log_level(tag)
    );

    // Filtering follows the application-wide policy
    for (LogLevel level : LOG_LEVELS) {
        TEST_ASSERT_EQUAL(
            is_log_enabled(level),
            is_log_enabled(tag, level)
        );
    }

    // Existing configuration unaffected
    TEST_ASSERT_EQUAL(
        LogLevel::TRACE,
        get_log_level(CLIMATE_TAG)
    );

    TEST_ASSERT_EQUAL(
        LogLevel::INFO,
        get_log_level()
    );

    // Invalid tag continues to inherit the default
    set_log_level(LogLevel::WARNING);

    TEST_ASSERT_EQUAL(
        LogLevel::WARNING,
        get_log_level(tag)
    );
}

static void assert_component_filtering_for_level(
    const char* tag,
    std::size_t row
) {
    for (std::size_t col = 0; col < 7; col++) {
        char message[160];

        snprintf(
            message,
            sizeof(message),
            "Tag: %s, default: %d, effective: %s, message: %s",
            tag,
            static_cast<int>(get_log_level()),
            LOG_LEVEL_NAMES[row],
            LOG_LEVEL_NAMES[col]
        );

        TEST_ASSERT_EQUAL_MESSAGE(
            FILTERING_MATRIX[row][col],
            is_log_enabled(tag, LOG_LEVELS[col]),
            message
        );
    }
}

static void assert_component_override_matrix(
    std::size_t default_row
) {
    set_log_level(LOG_LEVELS[default_row]);

    for (std::size_t override_row = 0;
         override_row < 7;
         override_row++) {

        TEST_ASSERT_TRUE(
            set_log_level(
                "Climate",
                LOG_LEVELS[override_row]
            )
        );

        TEST_ASSERT_EQUAL(
            LOG_LEVELS[override_row],
            get_log_level("Climate")
        );

        assert_component_filtering_for_level(
            "Climate", override_row
        );

        // The application-wide level must remain unchanged.
        TEST_ASSERT_EQUAL(
            LOG_LEVELS[default_row],
            get_log_level()
        );

        // An unrelated component must still inherit.
        TEST_ASSERT_EQUAL(
            LOG_LEVELS[default_row],
            get_log_level("Storage")
        );

        assert_component_filtering_for_level(
            "Storage", default_row
        );        
    }
}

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

void test_none_filtering() {
    assert_filtering_for_level(0);
}

void test_error_filtering() {
    assert_filtering_for_level(1);
}

void test_warning_filtering() {
    assert_filtering_for_level(2);
}

void test_info_filtering() {
    assert_filtering_for_level(3);
}

void test_debug_filtering() {
    assert_filtering_for_level(4);
}

void test_verbose_filtering() {
    assert_filtering_for_level(5);
}

void test_trace_filtering() {
    assert_filtering_for_level(6);
}


// --------------------------------
// Runtime change
// --------------------------------
void test_runtime_level_change() {
    set_log_level(LogLevel::INFO);
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::DEBUG));

    set_log_level(LogLevel::DEBUG);
    TEST_ASSERT_TRUE(is_log_enabled(LogLevel::DEBUG));

    set_log_level(LogLevel::WARNING);
    TEST_ASSERT_FALSE(is_log_enabled(LogLevel::DEBUG));
}


// --------------------------------
// State-management
// --------------------------------
void test_reinitialisation_restores_default() {
    set_log_level(LogLevel::TRACE);

    setup_logging();

    TEST_ASSERT_EQUAL(
        DEFAULT_LOG_LEVEL,
        get_log_level()
    );
}


void test_reinitialisation_with_explicit_level() {
    set_log_level(LogLevel::TRACE);

    setup_logging(LogLevel::ERROR);

    TEST_ASSERT_EQUAL(
        LogLevel::ERROR,
        get_log_level()
    );
}


void test_all_levels_can_be_set() {
    for (LogLevel level : LOG_LEVELS) {
        set_log_level(level);

        TEST_ASSERT_EQUAL(level, get_log_level());
    }
}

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
// Tag validity
// --------------------------------------------------
void test_empty_tag_uses_default() {
    assert_invalid_tag_uses_default("");
}

void test_null_tag_uses_default() {
    assert_invalid_tag_uses_default(nullptr);
}

void test_oversized_tag_uses_default() {
    assert_invalid_tag_uses_default(
        "1234567890123456789012345"
    );
}

// --------------------------------------------------
// Component-level filtering
// --------------------------------------------------
void test_component_inheritance_matrix() {
    for (std::size_t row = 0; row < 7; row++) {
        set_log_level(LOG_LEVELS[row]);

        TEST_ASSERT_EQUAL(
            LOG_LEVELS[row],
            get_log_level("Climate")
        );

        assert_component_filtering_for_level(
            "Climate", row
        );
    }
}

void test_component_matrix_default_none() {
    assert_component_override_matrix(0);
}

void test_component_matrix_default_error() {
    assert_component_override_matrix(1);
}

void test_component_matrix_default_warning() {
    assert_component_override_matrix(2);
}

void test_component_matrix_default_info() {
    assert_component_override_matrix(3);
}

void test_component_matrix_default_debug() {
    assert_component_override_matrix(4);
}

void test_component_matrix_default_verbose() {
    assert_component_override_matrix(5);
}

void test_component_matrix_default_trace() {
    assert_component_override_matrix(6);
}

void test_component_reset_matrix() {
    for (std::size_t default_row = 0;
         default_row < 7;
         default_row++) {

        set_log_level(LOG_LEVELS[default_row]);

        for (std::size_t override_row = 0;
             override_row < 7;
             override_row++) {

            TEST_ASSERT_TRUE(
                set_log_level(
                    "Climate",
                    LOG_LEVELS[override_row]
                )
            );

            TEST_ASSERT_TRUE(
                reset_log_level("Climate")
            );

            TEST_ASSERT_EQUAL(
                LOG_LEVELS[default_row],
                get_log_level("Climate")
            );

            assert_component_filtering_for_level(
                "Climate", default_row
            );
        }
    }
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------
int main() {
    UNITY_BEGIN();

    // Application-wide
    RUN_TEST(test_default_log_level);
    RUN_TEST(test_setup_with_explicit_level);
    RUN_TEST(test_set_log_level);
    RUN_TEST(test_runtime_level_change);

    RUN_TEST(test_none_filtering);
    RUN_TEST(test_error_filtering);
    RUN_TEST(test_warning_filtering);
    RUN_TEST(test_info_filtering);
    RUN_TEST(test_debug_filtering);
    RUN_TEST(test_verbose_filtering);
    RUN_TEST(test_trace_filtering);

    RUN_TEST(test_reinitialisation_restores_default);
    RUN_TEST(test_reinitialisation_with_explicit_level);
    RUN_TEST(test_all_levels_can_be_set);
    
    // Component-level
    RUN_TEST(test_unknown_component_inherits_default);
    RUN_TEST(test_set_component_override);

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
    
    // tag validity
    RUN_TEST(test_empty_tag_uses_default);
    RUN_TEST(test_null_tag_uses_default);
    RUN_TEST(test_oversized_tag_uses_default);
    
    // component-level filtering
    RUN_TEST(test_component_inheritance_matrix);

    RUN_TEST(test_component_matrix_default_none);
    RUN_TEST(test_component_matrix_default_error);
    RUN_TEST(test_component_matrix_default_warning);
    RUN_TEST(test_component_matrix_default_info);
    RUN_TEST(test_component_matrix_default_debug);
    RUN_TEST(test_component_matrix_default_verbose);
    RUN_TEST(test_component_matrix_default_trace);
    
    RUN_TEST(test_component_reset_matrix);
    
    return UNITY_END();
}
