#include "ringBuffer.h"

namespace ring_buffer_lab {

ring_buffer::ring_buffer(const int capacity) {
    if (capacity <= 0) {
        throw std::invalid_argument("capacity must be greater than zero");
    }
    capacity_ = capacity;
    buffer_   = std::make_unique<int[]>(capacity_);
}

ring_buffer::ring_buffer(ring_buffer&& other) noexcept {
    swap(*this, other);
}

ring_buffer& ring_buffer::operator=(ring_buffer&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    swap(*this, other);
    return *this;
}

void ring_buffer::swap(ring_buffer& a, ring_buffer& b) noexcept {
    std::swap(a.capacity_, b.capacity_);
    std::swap(a.buffer_, b.buffer_);
    std::swap(a.tail_, b.tail_);
    std::swap(a.head_, b.head_);
    std::swap(a.count_, b.count_);
}

void ring_buffer::write(const int value) {
    if (count_ == capacity_) {
        throw std::out_of_range("Buffer is full");
    }
    buffer_[head_] = value;
    count_++;
    head_ = (head_ + 1) % capacity_;
}

int ring_buffer::read() {
    if (empty()) {
        throw std::out_of_range("Buffer is empty");
    }
    count_--;
    int v = buffer_[tail_];
    tail_ = (tail_ + 1) % capacity_;
    return v;
}

void ring_buffer::clear() noexcept {
    head_  = 0;
    tail_  = 0;
    count_ = 0;
}

int ring_buffer::size() const noexcept {
    return count_;
}

int ring_buffer::capacity() const noexcept {
    return capacity_;
}

bool ring_buffer::empty() const noexcept {
    return count_ == 0;
}
} // namespace ring_buffer_lab
