#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <memory>
#include <stdexcept>
#include <utility>

namespace ring_buffer_lab {

class ring_buffer {
    int head_     = 0;
    int tail_     = 0;
    int capacity_ = 0;
    int count_    = 0;
    std::unique_ptr<int[]> buffer_;

public:
    explicit ring_buffer(const int capacity = 1);
    ring_buffer(const ring_buffer& other)            = delete;
    ring_buffer& operator=(const ring_buffer& other) = delete;

    ring_buffer(ring_buffer&& other) noexcept;

    ring_buffer& operator=(ring_buffer&& other) noexcept;

    ~ring_buffer() = default;

    static void swap(ring_buffer& a, ring_buffer& b) noexcept;

    void write(const int value);

    [[nodiscard]] int read();

    void clear() noexcept;

    [[nodiscard]] int size() const noexcept;

    [[nodiscard]] int capacity() const noexcept;

    [[nodiscard]] bool empty() const noexcept;
};

} // namespace ring_buffer_lab

#endif // RING_BUFFER_H
