// circular_buffer.h
#pragma once

#include <cstddef>

class CircularBuffer {

public:
    bool push(int value);
    bool get(std::size_t index, int& value) const;

    std::size_t size() const;
    std::size_t capacity() const;

    bool full() const;
    bool empty() const;

    void clear();

private:
    static constexpr std::size_t CAPACITY = 5;

    int buffer[CAPACITY] {};
    // std::size_t head = 0;    
    std::size_t next_write = 0;         // tail
    // std::size_t next_write = 0;     // tail
    // std::size_t next_read = 0;      // head; not essential, but see if it helps
    std::size_t count = 0;
};