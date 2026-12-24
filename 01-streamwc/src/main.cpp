#include "counter.h"
#include "reader.h"

#include <iostream>

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    try {
        streamwc::reader rdr(argc, argv);
        std::cout << rdr;
    } catch (const std::runtime_error& e) {
        std::cerr << e.what() << '\n';
        return 1;
    } catch (const std::invalid_argument& e) {
        std::cerr << e.what() << '\n';
        return 2;
    }
    return 0;
}
