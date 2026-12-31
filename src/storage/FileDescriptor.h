// FileDescriptor.h

#include <cstdio>
#include <unistd.h>
// #include <cerrno>
// #include <fcntl.h>
// #include <string>
// #include <memory>
// #include <utility>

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
    int _fd {-1};
};

FileDescriptor::~FileDescriptor() {
    close();
    std::printf("Destroyed\n");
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
    std::printf("Closed\n");
    return true;
}

bool FileDescriptor::is_valid() const {
    return _fd >= 0;
}

