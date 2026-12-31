// file_descriptor.cpp

#include <unistd.h>
#include "file_descriptor.h"
// class FileDescriptor {
// public:
//     explicit FileDescriptor(int fd) 
//         : _fd {fd}
//     {}

//     ~FileDescriptor();

//     FileDescriptor(const FileDescriptor&) = delete;
//     FileDescriptor& operator=(const FileDescriptor&) = delete;

//     int get() const {return _fd;}
//     bool is_valid() const;
//     bool close();
// private:
//     int _fd {-1};
// };

// static_assert(
//     !std::is_copy_constructible_v<FileDescriptor>
// );

// static_assert(
//     !std::is_copy_assignable_v<FileDescriptor>
// );

FileDescriptor::~FileDescriptor() {
    close();
}

bool FileDescriptor::close() {
    if (! is_valid()) {
        return true;
    }

    const int fd = _fd;
    _fd = -1;

    const bool closed = ::close(fd) == 0;
    if (!closed) {
        return false; 
    }
    return true;
}

bool FileDescriptor::is_valid() const {
    return _fd >= 0;
}
