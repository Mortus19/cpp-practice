#include "ringBuffer.h"

#include <format>
#include <iostream>

int main() {
    ring_buffer_lab::ring_buffer buffer(10);
    std::cout << "Input : \n";
    for (int i = 0; i < 5; i++) {
        std::cout << std::format("write : {}\n", i);
        buffer.write(i);
    }
    std::cout << "Output : \n";
    for (int i = 0; i < 5; i++) {
        std::cout << std::format("read: {}\n", buffer.read());
    }
}
