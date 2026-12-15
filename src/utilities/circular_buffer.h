// circular_buffer.h
#pragma once

#include <cstddef>

template <typename T, std::size_t Capacity>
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
    static_assert(Capacity > 0, "Capacity must be positive");

    // static constexpr std::size_t Capacity = Capacity;

    T buffer[Capacity] {};
    std::size_t next_write = 0;      
    std::size_t count = 0;
};


// write to the next_write/end
template <typename T, std::size_t Capacity>
void CircularBuffer<T, Capacity>::push(const T& value) {
    buffer[next_write] = value;
    next_write = (next_write + 1) % Capacity;
    if (count < Capacity) {
        count++;
    }
}


template <typename T, std::size_t Capacity>
bool CircularBuffer<T, Capacity>::get(std::size_t index, T& value) const {
    if (index >= count) {
        return false;
    }
    // translate logical index (param) to physical index
    // - When the buffer is partially filled, the oldest value is at physical index 0.
    // - When the buffer is full, the oldest value is at next_write.   
    const std::size_t oldest = full() ? next_write : 0;
    const std::size_t physical = (oldest + index) % Capacity;
    value = buffer[physical];
    return true;
}

template <typename T, std::size_t Capacity>
std::size_t CircularBuffer<T, Capacity>::size() const {
    return count;
}


template <typename T, std::size_t Capacity>
std::size_t CircularBuffer<T, Capacity>::capacity() const {
    return Capacity;
}


template <typename T, std::size_t Capacity>
bool CircularBuffer<T, Capacity>::full() const {
    return count == Capacity;
}


template <typename T, std::size_t Capacity>
bool CircularBuffer<T, Capacity>::empty() const {
    return count == 0;
}


template <typename T, std::size_t Capacity>
void CircularBuffer<T, Capacity>::clear() {
    next_write = 0;
    count = 0;
}    

