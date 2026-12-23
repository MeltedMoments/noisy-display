// filename.cpp

#include <cstring>
#include <algorithm>

#include "filename.h"

const char* extract_filename(const char* path) {
    if (path == nullptr) {
        return path;
    }

    // look for the last forward and backward slash
    const char* forward = std::strrchr(path, '/');
    const char* backward = std::strrchr(path, '\\');

    // if neither found, return the original string
    if (forward == nullptr && backward == nullptr) {
        return path;
    }

    // if forward not found, return the backward (won't be null)
    if (forward == nullptr) {
        return backward + 1;
    }

    // if backward not found, return the forward (won't be null)
    if (backward == nullptr) {
        return forward + 1;
    }

    // return the last of the forward/backward (neither is null)
    return std::max(forward, backward) + 1;
}
