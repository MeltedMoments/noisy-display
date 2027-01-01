// file_descriptor.h
#pragma once

#include <type_traits>

class FileDescriptor {
public:
    explicit FileDescriptor(int fd) 
        : _fd {fd}
    {}

    ~FileDescriptor();

    FileDescriptor(const FileDescriptor&) = delete;
    FileDescriptor& operator=(const FileDescriptor&) = delete;

    int get() const {return _fd;}
    bool is_valid() const;
    bool close();
private:
    static constexpr char TAG[] = "FileDescriptor";    // Logging
    int _fd {-1};
};

static_assert(
    !std::is_copy_constructible_v<FileDescriptor>
);

static_assert(
    !std::is_copy_assignable_v<FileDescriptor>
);
