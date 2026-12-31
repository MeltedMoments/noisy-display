// file_descriptor.cpp

#include <unistd.h>
#include "file_descriptor.h"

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
