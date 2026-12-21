// component_log_levels.h
#pragma once

#include <array>
#include <cstring>
#include "logger.h"

class ComponentLogLevels {
public:
    std::size_t capacity() const;
    std::size_t size() const;
    bool is_empty() const;

    bool put(const char* tag, LogLevel level);
    bool get(const char* tag, LogLevel& level) const;
    bool remove(const char* tag);

    void clear();

private:
    static constexpr std::size_t MAX_COMPONENTS = 16;
    static constexpr std::size_t MAX_TAG_LENGTH = 24;
    struct ComponentLogLevel {
        char tag[MAX_TAG_LENGTH + 1];
        LogLevel level;
        bool in_use;
    };
    std::array<ComponentLogLevel, MAX_COMPONENTS> component_levels {};

    bool empty_index(std::size_t& index) const;
    bool tag_index(const char* tag, std::size_t& index) const;
    bool is_tag_valid(const char* tag) const;
    bool add(const char* tag, LogLevel level);
};
