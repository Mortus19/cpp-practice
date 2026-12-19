#include "algoSum.h"
#include <iostream>

int main() {
    std::vector<long long> v = {0, 1, 2, 3, 4, 5};
    std::cout << "vector : ";
    for (auto x : v) {
        std::cout << x << ' ';
    }
    std::cout << '\n';
    std::cout << "Sum : " << sumVector(v) << '\n';
    return 0;
}