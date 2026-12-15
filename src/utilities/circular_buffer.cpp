// circular_buffer.h

#include <cstddef>
#include "circular_buffer.h"


// void push(int value);
//     bool get(std::size_t index, int& value) const;

std::size_t CircularBuffer::size() const {
    return count;
}


std::size_t CircularBuffer::capacity() const {
    return CAPACITY;
}


bool CircularBuffer::full() const {
    return count == CAPACITY;
}

bool CircularBuffer::empty() const {
    return count == 0;
}

//     void clear();

// private:
//     static constexpr std::size_t CAPACITY = 5;

//     int buffer[CAPACITY] {};
//     std::size_t next_write = 0;
//     std::size_t count = 0;
// };