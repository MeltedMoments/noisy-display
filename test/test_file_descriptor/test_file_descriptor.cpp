// test_file_descriptor.cpp

#include <unity.h>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <type_traits>
#include <string>

#include "storage/FileDescriptor.h"

static std::string test_path;

void setUp() {
    char path[] = "/tmp/file_descriptor_test_XXXXXX";

    const int fd = ::mkstemp(path);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(0, fd);

    test_path = path;

    TEST_ASSERT_EQUAL_INT(0, ::close(fd));
}

void tearDown() {
    ::unlink(test_path.c_str());
    test_path.clear();
}

// --------------------------------------------------
// Test helpers
// --------------------------------------------------

static int open_test_file() {
    const int fd = ::open(test_path.c_str(), O_RDONLY);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(0, fd);
    return fd;
}

static void assert_fd_open(int fd) {
    TEST_ASSERT_GREATER_OR_EQUAL_INT(
        0, ::fcntl(fd, F_GETFD)
    );
}

static void assert_fd_closed(int fd) {
    const int result = ::fcntl(fd, F_GETFD);
    const int error = errno;

    TEST_ASSERT_EQUAL_INT(-1, result);
    TEST_ASSERT_EQUAL_INT(EBADF, error);
}

// --------------------------------------------------
// Construction
// --------------------------------------------------
static void test_valid_descriptor() {
    const int fd = open_test_file();

    FileDescriptor file{fd};

    TEST_ASSERT_TRUE(file.is_valid());
    TEST_ASSERT_EQUAL_INT(fd, file.get());

    assert_fd_open(fd);
}


// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    // construction
    RUN_TEST(test_valid_descriptor);

    return UNITY_END();
}

