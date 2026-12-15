// circular_buffer.h
#pragma once

#include <cstddef>
#include "circular_buffer.h"


// void push(int value);
//     bool get(std::size_t index, int& value) const;

std::size_t CircularBuffer::size() const {
    return CAPACITY;
}
//     std::size_t capacity() const;

//     bool full() const;
//     bool empty() const;

//     void clear();

// private:
//     static constexpr std::size_t CAPACITY = 5;

//     int buffer[CAPACITY] {};
//     std::size_t next_write = 0;
//     std::size_t count = 0;
// };