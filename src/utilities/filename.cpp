// filename.cpp

#include <cstring>
#include <algorithm>

const char* extract_filename(const char* path) {
    if (path == nullptr) {
        return path;
    }

    // look for the last forward and backward slash
    const char* forward = std::strrchr(path, '/');
    const char* backward = std::strrchr(path, '\\');

    if (forward == nullptr && backward == nullptr) {
        // neither found, return the original string
        return path;
    }

    // Check forward ptr, if not null, then check the back ptr
    if (forward) {
        return backward == nullptr ? forward + 1 : std::max(forward, backward) + 1;
    }

    // Forward ptr is null, backptr is not null (otherwise rejected earlier)
    return backward + 1;
}
