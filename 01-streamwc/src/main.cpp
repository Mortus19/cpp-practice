#include "Counter.h"

#include <iostream>

int main(int argc, char** argv) {
    streamwc::Counter counter;
    const int64_t max_buffer_size = 1024 * 1024;
    char buffer[max_buffer_size];
    while (true) {
        std::cin.read(buffer, max_buffer_size);
        int64_t size = std::cin.gcount();
        if (size == 0) {
            break;
        }
        std::string_view data(buffer, size);
        counter.consume(data);
    }
    std::cout << counter;
    return 0;
}
