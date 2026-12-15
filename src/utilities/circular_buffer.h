// circular_buffer.h
#pragma once

#include <cstddef>

template <typename T>
class CircularBuffer {

public:
    void push(const T& value);
    bool get(std::size_t index, T& value) const;

    std::size_t size() const;
    std::size_t capacity() const;

    bool full() const;
    bool empty() const;

    void clear();

private:
    static constexpr std::size_t CAPACITY = 5;

    T buffer[CAPACITY] {};
    std::size_t next_write = 0;      
    std::size_t count = 0;
};


// write to the next_write/end
template <typename T>
void CircularBuffer<T>::push(const T& value) {
    buffer[next_write] = value;
    next_write = (next_write + 1) % CAPACITY;
    if (count < CAPACITY) {
        count++;
    }
}


template <typename T>
bool CircularBuffer<T>::get(std::size_t index, T& value) const {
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

template <typename T>

std::size_t CircularBuffer<T>::size() const {
    return count;
}


template <typename T>
std::size_t CircularBuffer<T>::capacity() const {
    return CAPACITY;
}


template <typename T>
bool CircularBuffer<T>::full() const {
    return count == CAPACITY;
}


template <typename T>
bool CircularBuffer<T>::empty() const {
    return count == 0;
}


template <typename T>
void CircularBuffer<T>::clear() {
    next_write = 0;
    count = 0;
}    

