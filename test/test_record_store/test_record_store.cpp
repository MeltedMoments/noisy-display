
#include <unity.h>

void run_construction_tests();
void run_file_lifecycle_tests();
void run_header_tests();
void run_metadata_tests();
void run_append_tests();
void run_read_tests();
void run_recovery_tests();
void run_concurrent_tests();


// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    run_construction_tests();
    run_file_lifecycle_tests();
    run_header_tests();
    run_metadata_tests();
    run_append_tests();
    run_read_tests();
    run_recovery_tests();
    run_concurrent_tests();

    return UNITY_END();
}
