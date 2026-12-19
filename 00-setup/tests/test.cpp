#include "algoSum.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <random>

TEST(SumTest, TrivialVector) {
    std::vector<long long> v = {0, 1, 2, 3, 4, 5};
    EXPECT_EQ(15ll, sumVector(v));
}

TEST(SumTest, EmptyVector) {
    std::vector<long long> v;
    EXPECT_EQ(sumVector(v), 0LL);
}

TEST(SumTest, SingleElement) {
    std::vector<long long> v = {42};
    EXPECT_EQ(sumVector(v), 42LL);
}

TEST(SumTest, NegativeNumbers) {
    std::vector<long long> v = {-1, -2, -3, -4};
    EXPECT_EQ(sumVector(v), -10LL);
}

TEST(SumTest, MixedNumbers) {
    std::vector<long long> v = {-10, 5, -3, 20};
    EXPECT_EQ(sumVector(v), 12LL);
}

TEST(SumTest, AllZeros) {
    std::vector<long long> v = {0, 0, 0, 0};
    EXPECT_EQ(sumVector(v), 0LL);
}

TEST(SumTest, ZeroSum) {
    std::vector<long long> v = {-10, 10, -5, 5};
    EXPECT_EQ(sumVector(v), 0LL);
}

TEST(SumTest, LargeValues) {
    std::vector<long long> v = {3'000'000'000LL, 4'000'000'000LL};
    EXPECT_EQ(sumVector(v), 7'000'000'000LL);
}

TEST(SumTest, LargeVector) {
    std::vector<long long> v(100'000, 42);
    EXPECT_EQ(sumVector(v), 4'200'000LL);
}

TEST(SumTest, Randomized) {
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> sizeDist(0, 1000);
    std::uniform_int_distribution<long long> valueDist(-1000000, 1000000);

    for (int t = 0; t < 1000; ++t) {
        std::vector<long long> v(sizeDist(rng));

        for (auto& x : v) {
            x = valueDist(rng);
        }

        const auto expected = std::accumulate(v.begin(), v.end(), 0LL);

        ASSERT_EQ(sumVector(v), expected) << "Iteration: " << t;
    }
}