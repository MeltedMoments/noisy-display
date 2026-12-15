// circular_buffer.h

#include <cstddef>
#include <stdio.h>
#include <algorithm>
#include "circular_buffer.h"


// write to the next_write/end
void CircularBuffer::push(int value) {
    buffer[next_write] = value;
    next_write = (next_write + 1) % CAPACITY;
    count++;
    count = std::min(count, CAPACITY);   
    // printf("Hello size: %ld next: %ld\n", size, head);
}


bool CircularBuffer::get(std::size_t index, int& value) const {
    if (index >= count) {
        return false;
    }
    // translate logical index (param) to physical index
    // - When the buffer is partially filled, the oldest value is at physical index 0.
    // - When the buffer is full, the oldest value is at next_write.   
    const std::size_t oldest = full() ? next_write : 0;
    const std::size_t physical = (oldest + index) % CAPACITY;
    value = buffer[physical];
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

void CircularBuffer::clear() {
    next_write = 0;
    count = 0;
}

// private:
//     static constexpr std::size_t CAPACITY = 5;

//     int buffer[CAPACITY] {};
//     std::size_t head = 0;
//     std::size_t size = 0;
// };