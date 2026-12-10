#pragma once
#include <boost/circular_buffer.hpp>
#include <algorithm>
#include <utility>


template <typename T>
class GrowingCircularBuffer {
public:
    explicit GrowingCircularBuffer(std::size_t initial_capacity = 16)
        : cb_(initial_capacity) {}

    void push_back(T&& item) {
        if (cb_.full()) {
            // Double capacity (handle 0 if default-constructed)
            std::size_t new_cap = std::max<std::size_t>(1, cb_.capacity() * 2);
            cb_.set_capacity(new_cap);
        }
        cb_.push_back(std::forward<T>(item));
    }

    void push_back(T& item) {
        if (cb_.full()) {
            // Double capacity (handle 0 if default-constructed)
            std::size_t new_cap = std::max<std::size_t>(1, cb_.capacity() * 2);
            cb_.set_capacity(new_cap);
        }
        cb_.push_back(item);
    }
    bool empty() { return cb_.empty(); }
    void pop_front() { cb_.pop_front(); }
    T& front() { return cb_.front(); }
    const T& front() const { return cb_.front(); }
    bool empty() const { return cb_.empty(); }
    std::size_t size() const { return cb_.size(); }
    std::size_t capacity() const { return cb_.capacity(); }
    auto begin() { return cb_.begin(); }
    auto end() { return cb_.end(); }
    void clear() { return cb_.clear(); }
private:
    boost::circular_buffer<T> cb_;
};