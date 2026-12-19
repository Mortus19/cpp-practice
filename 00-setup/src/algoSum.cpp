#include "algoSum.h"

long long sumVector(std::vector<long long> &v) {
    long long sum = 0;
    for (auto x : v) {
        sum += x;
    }
    return sum;
}