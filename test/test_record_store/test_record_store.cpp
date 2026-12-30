
#include <unity.h>

void run_construction_tests();
void run_file_lifecycle_tests();
void run_header_tests();
void run_metadata_tests();

// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    run_construction_tests();
    run_file_lifecycle_tests();
    run_header_tests();
    run_metadata_tests();

    return UNITY_END();
}
