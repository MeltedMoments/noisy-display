// circular_buffer.h

#include <cstddef>
#include <stdio.h>
#include <algorithm>
#include "circular_buffer.h"


void CircularBuffer::push(int value) {
    buffer[next_write] = value;
    next_write = (next_write + 1) % CAPACITY;
    count++;
    count = std::min(count, CAPACITY);   
    printf("Hello count: %ld next: %ld\n", count, next_write);
}


bool CircularBuffer::get(std::size_t index, int& value) const {
    if (index < 0 || index > CAPACITY) {
        return false;
    }
    value = buffer[index];
    return true;
}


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