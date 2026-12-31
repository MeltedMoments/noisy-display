// test_file_descriptor.cpp

#include <unity.h>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <type_traits>
#include <string>

#include "storage/file_descriptor.h"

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

static void return_early(int fd) {
    FileDescriptor file{fd};

    assert_fd_open(fd);

    return;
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

static void test_invalid_descriptor() {
    FileDescriptor file{-1};

    TEST_ASSERT_FALSE(file.is_valid());
    TEST_ASSERT_EQUAL_INT(-1, file.get());
}

static void test_negative_descriptor() {
    FileDescriptor file{-5};

    TEST_ASSERT_FALSE(file.is_valid());
}

// --------------------------------------------------
// RAII
// --------------------------------------------------
static void test_destructor_closes_descriptor() {
    const int fd = open_test_file();

    {
        FileDescriptor file{fd};

        assert_fd_open(fd);
    }

    assert_fd_closed(fd);
}

static void test_early_return_closes_descriptor() {
    const int fd = open_test_file();

    return_early(fd);

    assert_fd_closed(fd);
}

static void test_independent_descriptors() {
    const int fd1 = open_test_file();
    const int fd2 = open_test_file();

    {
        FileDescriptor first{fd1};

        {
            FileDescriptor second{fd2};

            assert_fd_open(fd1);
            assert_fd_open(fd2);
        }

        assert_fd_open(fd1);
        assert_fd_closed(fd2);
    }

    assert_fd_closed(fd1);
}


// --------------------------------------------------
// Explicit closing
// --------------------------------------------------
static void test_explicit_close() {
    const int fd = open_test_file();

    FileDescriptor file{fd};

    TEST_ASSERT_TRUE(file.close());

    TEST_ASSERT_FALSE(file.is_valid());
    TEST_ASSERT_EQUAL_INT(-1, file.get());

    assert_fd_closed(fd);
}


static void test_repeated_close() {
    const int fd = open_test_file();

    FileDescriptor file{fd};

    TEST_ASSERT_TRUE(file.close());
    TEST_ASSERT_TRUE(file.close());
    TEST_ASSERT_TRUE(file.close());

    TEST_ASSERT_FALSE(file.is_valid());

    assert_fd_closed(fd);
}


static void test_close_invalid_descriptor() {
    FileDescriptor file{-1};

    TEST_ASSERT_TRUE(file.close());
    TEST_ASSERT_FALSE(file.is_valid());
}

static void test_destructor_after_explicit_close() {
    const int fd = open_test_file();

    {
        FileDescriptor file{fd};

        TEST_ASSERT_TRUE(file.close());
        assert_fd_closed(fd);

        // Reopen the file using the same descriptor number.
        const int another_fd = open_test_file();

        if (another_fd != fd) {
            TEST_ASSERT_EQUAL_INT(
                fd, ::dup2(another_fd, fd)
            );

            TEST_ASSERT_EQUAL_INT(
                0, ::close(another_fd)
            );
        }

        assert_fd_open(fd);
    }

    // The original FileDescriptor must not have closed
    // the newly opened descriptor.
    assert_fd_open(fd);

    TEST_ASSERT_EQUAL_INT(0, ::close(fd));
}

static void test_failed_close_relinquishes_ownership() {
    const int fd = open_test_file();

    FileDescriptor file{fd};

    // Deliberately violate the ownership contract.
    TEST_ASSERT_EQUAL_INT(0, ::close(fd));

    // The underlying descriptor is no longer open.
    TEST_ASSERT_FALSE(file.close());

    // The object must relinquish ownership anyway.
    TEST_ASSERT_FALSE(file.is_valid());
    TEST_ASSERT_EQUAL_INT(-1, file.get());

    // Subsequent calls should be successful no-ops.
    TEST_ASSERT_TRUE(file.close());
}
// --------------------------------------------------
// Copy protection
// --------------------------------------------------
static void test_not_copy_constructible() {
    TEST_ASSERT_FALSE(
        std::is_copy_constructible_v<FileDescriptor>
    );
}


static void test_not_copy_assignable() {
    TEST_ASSERT_FALSE(
        std::is_copy_assignable_v<FileDescriptor>
    );
}
// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    UNITY_BEGIN();

    // construction
    RUN_TEST(test_valid_descriptor);
    RUN_TEST(test_invalid_descriptor);
    RUN_TEST(test_negative_descriptor);

    // RAII
    RUN_TEST(test_destructor_closes_descriptor);
    RUN_TEST(test_early_return_closes_descriptor);
    RUN_TEST(test_independent_descriptors);

    // explicit closing
    RUN_TEST(test_explicit_close);
    RUN_TEST(test_repeated_close);
    RUN_TEST(test_close_invalid_descriptor);
    RUN_TEST(test_destructor_after_explicit_close);
    RUN_TEST(test_failed_close_relinquishes_ownership);

    // copy protection
    RUN_TEST(test_not_copy_constructible);
    RUN_TEST(test_not_copy_assignable);

    return UNITY_END();
}

