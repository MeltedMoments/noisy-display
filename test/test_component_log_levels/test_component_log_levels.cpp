// test_logger.cpp

#include <unity.h>
#include <cstdio>
#include <cstring>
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
static void assert_invalid_tag_rejected(const char* tag) {
    // Establish an existing entry
    TEST_ASSERT_TRUE(
        components.put(VALID_TAG, LogLevel::INFO)
    );

    const std::size_t original_size = components.size();

    // Insertion rejected
    TEST_ASSERT_FALSE(
        components.put(tag, LogLevel::DEBUG)
    );

    // Retrieval rejected
    LogLevel level = LogLevel::TRACE;

    TEST_ASSERT_FALSE(
        components.get(tag, level)
    );

    // Output parameter unchanged
    TEST_ASSERT_EQUAL(LogLevel::TRACE, level);

    // Removal rejected
    TEST_ASSERT_FALSE(
        components.remove(tag)
    );

    // Collection size unchanged
    TEST_ASSERT_EQUAL(original_size, components.size());

    // Existing entry unaffected
    TEST_ASSERT_TRUE(
        components.get(VALID_TAG, level)
    );

    TEST_ASSERT_EQUAL(LogLevel::INFO, level);
}

static void make_tag(
    std::size_t index,
    char* tag,
    std::size_t buffer_size
) {
    std::snprintf(tag, buffer_size, "Component%zu", index);
}

static void fill_to_capacity() {
    char tag[25];

    for (std::size_t i = 0; i < components.capacity(); i++) {
        make_tag(i, tag, sizeof(tag));

        TEST_ASSERT_TRUE_MESSAGE(
            components.put(tag, LogLevel::INFO),
            tag
        );
    }

    TEST_ASSERT_EQUAL(
        components.capacity(),
        components.size()
    );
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

void test_empty_tag_rejected() {
    assert_invalid_tag_rejected(EMPTY_TAG);
}

void test_null_tag_rejected() {
    assert_invalid_tag_rejected(nullptr);
}

void test_oversized_tag_rejected() {
    assert_invalid_tag_rejected(TOO_LONG_TAG);
}

void test_oversized_tag_does_not_overwrite() {
    TEST_ASSERT_TRUE(
        components.put(MAX_LENGTH_TAG, LogLevel::INFO)
    );

    TEST_ASSERT_FALSE(
        components.put(TOO_LONG_TAG, LogLevel::DEBUG)
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(
        components.get(MAX_LENGTH_TAG, level)
    );

    TEST_ASSERT_EQUAL(LogLevel::INFO, level);
    TEST_ASSERT_EQUAL(1, components.size());
}

void test_invalid_tags_do_not_consume_capacity() {
    TEST_ASSERT_FALSE(
        components.put(nullptr, LogLevel::DEBUG)
    );

    TEST_ASSERT_FALSE(
        components.put(EMPTY_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_FALSE(
        components.put(TOO_LONG_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(0, components.size());
    TEST_ASSERT_TRUE(components.is_empty());

    TEST_ASSERT_TRUE(
        components.put(VALID_TAG, LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(1, components.size());
}
// --------------------------------------------------
// Capacity tests
// --------------------------------------------------
void test_initial_capacity() {
    TEST_ASSERT_EQUAL(16, components.capacity());
    TEST_ASSERT_EQUAL(0, components.size());
    TEST_ASSERT_TRUE(components.is_empty());
}

void test_fill_to_capacity() {
    fill_to_capacity();

    TEST_ASSERT_FALSE(components.is_empty());

    char tag[25];

    for (std::size_t i = 0; i < components.capacity(); i++) {
        make_tag(i, tag, sizeof(tag));

        LogLevel level = LogLevel::NONE;

        TEST_ASSERT_TRUE_MESSAGE(
            components.get(tag, level),
            tag
        );

        TEST_ASSERT_EQUAL(LogLevel::INFO, level);
    }
}

void test_insert_when_full() {
    fill_to_capacity();

    TEST_ASSERT_FALSE(
        components.put("Overflow", LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(
        components.capacity(),
        components.size()
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_FALSE(
        components.get("Overflow", level)
    );

    // Verify that all original entries remain intact
    char tag[25];

    for (std::size_t i = 0; i < components.capacity(); i++) {
        make_tag(i, tag, sizeof(tag));

        TEST_ASSERT_TRUE(components.get(tag, level));
        TEST_ASSERT_EQUAL(LogLevel::INFO, level);
    }
}

void test_update_when_full() {
    fill_to_capacity();

    TEST_ASSERT_TRUE(
        components.put("Component0", LogLevel::TRACE)
    );

    TEST_ASSERT_EQUAL(
        components.capacity(),
        components.size()
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(
        components.get("Component0", level)
    );

    TEST_ASSERT_EQUAL(LogLevel::TRACE, level);

    // Another entry remains unaffected
    TEST_ASSERT_TRUE(
        components.get("Component1", level)
    );

    TEST_ASSERT_EQUAL(LogLevel::INFO, level);
}

void test_reuse_freed_slot() {
    fill_to_capacity();

    TEST_ASSERT_TRUE(
        components.remove("Component5")
    );

    TEST_ASSERT_EQUAL(
        components.capacity() - 1,
        components.size()
    );

    TEST_ASSERT_TRUE(
        components.put("Replacement", LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(
        components.capacity(),
        components.size()
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(
        components.get("Replacement", level)
    );

    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);

    TEST_ASSERT_FALSE(
        components.get("Component5", level)
    );
}

void test_lookup_across_unused_slots() {
    fill_to_capacity();

    TEST_ASSERT_TRUE(components.remove("Component0"));
    TEST_ASSERT_TRUE(components.remove("Component2"));
    TEST_ASSERT_TRUE(components.remove("Component4"));

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(
        components.get("Component1", level)
    );
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_TRUE(
        components.get("Component3", level)
    );
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_TRUE(
        components.get("Component5", level)
    );
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_EQUAL(
        components.capacity() - 3,
        components.size()
    );
}

void test_repeated_slot_reuse() {
    fill_to_capacity();

    for (std::size_t i = 0; i < 50; i++) {
        TEST_ASSERT_TRUE(
            components.remove("Component0")
        );

        TEST_ASSERT_EQUAL(
            components.capacity() - 1,
            components.size()
        );

        TEST_ASSERT_TRUE(
            components.put("Component0", LogLevel::DEBUG)
        );

        TEST_ASSERT_EQUAL(
            components.capacity(),
            components.size()
        );

        LogLevel level = LogLevel::NONE;

        TEST_ASSERT_TRUE(
            components.get("Component0", level)
        );

        TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);
    }
}

void test_clear_restores_full_capacity() {
    fill_to_capacity();

    const std::size_t original_capacity =
        components.capacity();

    components.clear();

    TEST_ASSERT_TRUE(components.is_empty());
    TEST_ASSERT_EQUAL(0, components.size());

    TEST_ASSERT_EQUAL(
        original_capacity,
        components.capacity()
    );

    // Previous entries must no longer be accessible
    char tag[25];
    LogLevel level = LogLevel::NONE;

    for (std::size_t i = 0; i < original_capacity; i++) {
        make_tag(i, tag, sizeof(tag));

        TEST_ASSERT_FALSE(
            components.get(tag, level)
        );
    }

    // All slots should be available again
    fill_to_capacity();
}

// --------------------------------------------------
// Tag comparison
// --------------------------------------------------
void test_tags_compared_by_content() {
    char tag1[] = "Climate";
    char tag2[] = "Climate";

    TEST_ASSERT_TRUE(
        components.put(tag1, LogLevel::INFO)
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(components.get(tag2, level));
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    // Updating via a different string should update
    // the existing entry, not create another one.
    TEST_ASSERT_TRUE(
        components.put(tag2, LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(1, components.size());

    TEST_ASSERT_TRUE(components.get(tag1, level));
    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);

    TEST_ASSERT_TRUE(components.remove(tag2));
    TEST_ASSERT_TRUE(components.is_empty());
}

void test_tags_are_case_sensitive() {
    TEST_ASSERT_TRUE(
        components.put("Climate", LogLevel::INFO)
    );

    TEST_ASSERT_TRUE(
        components.put("climate", LogLevel::DEBUG)
    );

    TEST_ASSERT_EQUAL(2, components.size());

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(components.get("Climate", level));
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_TRUE(components.get("climate", level));
    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);

    TEST_ASSERT_FALSE(components.get("CLIMATE", level));
}

void test_tags_with_common_prefix() {
    TEST_ASSERT_TRUE(
        components.put("Climate", LogLevel::INFO)
    );

    TEST_ASSERT_TRUE(
        components.put("ClimateHistory", LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        components.put("ClimateConfig", LogLevel::WARNING)
    );

    TEST_ASSERT_EQUAL(3, components.size());

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(components.get("Climate", level));
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_TRUE(components.get("ClimateHistory", level));
    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);

    TEST_ASSERT_TRUE(components.get("ClimateConfig", level));
    TEST_ASSERT_EQUAL(LogLevel::WARNING, level);

    TEST_ASSERT_FALSE(components.get("Clim", level));
}

// --------------------------------------------------
// string ownership
// --------------------------------------------------
void test_tag_string_is_copied() {
    char tag[] = "Climate";

    TEST_ASSERT_TRUE(
        components.put(tag, LogLevel::DEBUG)
    );

    // Modify the caller's original string.
    tag[0] = 'X';

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(
        components.get("Climate", level)
    );

    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);

    TEST_ASSERT_FALSE(
        components.get("Xlimate", level)
    );

    TEST_ASSERT_EQUAL(1, components.size());
}


void test_reuse_of_caller_tag_buffer() {
    char tag[25];

    std::strcpy(tag, "Climate");

    TEST_ASSERT_TRUE(
        components.put(tag, LogLevel::INFO)
    );

    std::strcpy(tag, "Storage");

    TEST_ASSERT_TRUE(
        components.put(tag, LogLevel::DEBUG)
    );

    std::strcpy(tag, "WiFi");

    TEST_ASSERT_TRUE(
        components.put(tag, LogLevel::WARNING)
    );

    // Overwrite the original buffer again.
    std::strcpy(tag, "Unused");

    TEST_ASSERT_EQUAL(3, components.size());

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(components.get("Climate", level));
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_TRUE(components.get("Storage", level));
    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);

    TEST_ASSERT_TRUE(components.get("WiFi", level));
    TEST_ASSERT_EQUAL(LogLevel::WARNING, level);

    TEST_ASSERT_FALSE(components.get("Unused", level));
}

void test_reused_slot_with_shorter_tag() {
    TEST_ASSERT_TRUE(
        components.put("ClimateHistory", LogLevel::DEBUG)
    );

    TEST_ASSERT_TRUE(
        components.remove("ClimateHistory")
    );

    TEST_ASSERT_TRUE(
        components.put("WiFi", LogLevel::INFO)
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(components.get("WiFi", level));
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_FALSE(
        components.get("ClimateHistory", level)
    );

    TEST_ASSERT_EQUAL(1, components.size());
}

// --------------------------------------------------
// independent instances
// --------------------------------------------------
void test_new_instance_is_empty() {
    ComponentLogLevels other;

    TEST_ASSERT_TRUE(other.is_empty());
    TEST_ASSERT_EQUAL(0, other.size());

    TEST_ASSERT_EQUAL(
        components.capacity(),
        other.capacity()
    );
}

void test_instances_are_independent() {
    ComponentLogLevels first;
    ComponentLogLevels second;

    TEST_ASSERT_TRUE(
        first.put("Climate", LogLevel::INFO)
    );

    TEST_ASSERT_TRUE(second.is_empty());

    TEST_ASSERT_TRUE(
        second.put("Climate", LogLevel::TRACE)
    );

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(first.get("Climate", level));
    TEST_ASSERT_EQUAL(LogLevel::INFO, level);

    TEST_ASSERT_TRUE(second.get("Climate", level));
    TEST_ASSERT_EQUAL(LogLevel::TRACE, level);

    TEST_ASSERT_EQUAL(1, first.size());
    TEST_ASSERT_EQUAL(1, second.size());
}

void test_clear_does_not_affect_other_instance() {
    ComponentLogLevels first;
    ComponentLogLevels second;

    TEST_ASSERT_TRUE(
        first.put("Climate", LogLevel::INFO)
    );

    TEST_ASSERT_TRUE(
        second.put("Storage", LogLevel::DEBUG)
    );

    first.clear();

    TEST_ASSERT_TRUE(first.is_empty());
    TEST_ASSERT_EQUAL(1, second.size());

    LogLevel level = LogLevel::NONE;

    TEST_ASSERT_TRUE(second.get("Storage", level));
    TEST_ASSERT_EQUAL(LogLevel::DEBUG, level);
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------
int main() {
    UNITY_BEGIN();

    // defaults, init state
    RUN_TEST(test_update_component_override);
    RUN_TEST(test_component_levels_are_independent);

    // tag validity
    RUN_TEST(test_single_character_tag);
    RUN_TEST(test_max_length_tag);
    RUN_TEST(test_empty_tag_rejected);
    RUN_TEST(test_null_tag_rejected);
    RUN_TEST(test_oversized_tag_rejected);
    RUN_TEST(test_oversized_tag_does_not_overwrite);
    RUN_TEST(test_invalid_tags_do_not_consume_capacity);
    
    // capacity 
    RUN_TEST(test_initial_capacity);
    RUN_TEST(test_fill_to_capacity);
    RUN_TEST(test_insert_when_full);
    RUN_TEST(test_update_when_full);
    RUN_TEST(test_reuse_freed_slot);
    RUN_TEST(test_lookup_across_unused_slots);
    RUN_TEST(test_repeated_slot_reuse);
    RUN_TEST(test_clear_restores_full_capacity);

    // tag comparison
    RUN_TEST(test_tags_compared_by_content);
    RUN_TEST(test_tags_are_case_sensitive);
    RUN_TEST(test_tags_with_common_prefix);

    // string ownership
    RUN_TEST(test_tag_string_is_copied);
    RUN_TEST(test_reuse_of_caller_tag_buffer);
    RUN_TEST(test_reused_slot_with_shorter_tag);

    // independent instances
    RUN_TEST(test_new_instance_is_empty);
    RUN_TEST(test_instances_are_independent);
    RUN_TEST(test_clear_does_not_affect_other_instance);

    return UNITY_END();
}
