#include "counter.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <random>
#include <string>
#include <string_view>

namespace {

struct expected {
    std::uint64_t lines;
    std::uint64_t words;
    std::uint64_t bytes;
};

struct sample {
    const char* name;
    std::string_view input;
    expected expect;
};

constexpr std::array k_samples{
    sample{"Empty", "", {0, 0, 0}},
    sample{"SingleWord", "abc", {0, 1, 3}},
    sample{"ThreeWords", "a b\ncd", {1, 3, 6}},
    sample{"CRLF", "a\r\nb\t\t", {1, 2, 6}},
    sample{"Binary", std::string_view{"a\0b \xFF\n", 6}, {1, 2, 6}},
    sample{"VerticalTabAndFormFeed", "a\vb\fc", {0, 3, 5}},
    sample{"HighByte",
        "a\xA0"
        "z",
        {0, 1, 3}},
    sample{"OnlySeparators", " \t\n\v\f\r", {1, 0, 6}},
    sample{"RepeatedNewlines", "\n\n\n", {3, 0, 3}},
    sample{"LeadingAndTrailingSeparators", "\t  hello  \r\nworld\t", {1, 2, 18}},
    sample{"NoFinalNewline", "a\nlast", {1, 2, 6}},
    sample{"CarriageReturns", "a\rb\r", {0, 2, 4}},
    sample{"OnlyNul", std::string_view{"\0", 1}, {0, 1, 1}},
    sample{"HighBytesAndNul", std::string_view{"\x80\xFF\0\xA0", 4}, {0, 1, 4}},
};

void expect_counts(const streamwc::counter& counter, expected expected) {
    const auto actual = counter.counts();
    EXPECT_EQ(actual[0], expected.lines);
    EXPECT_EQ(actual[1], expected.words);
    EXPECT_EQ(actual[2], expected.bytes);
}

class CounterSampleTest : public ::testing::TestWithParam<sample> {};

TEST_P(CounterSampleTest, WholeChunk) {
    const auto& sample = GetParam();
    streamwc::counter counter;
    counter.consume(sample.input);
    expect_counts(counter, sample.expect);
}

TEST_P(CounterSampleTest, EveryTwoWaySplit) {
    const auto& sample = GetParam();
    for (std::size_t split = 0; split <= sample.input.size(); ++split) {
        SCOPED_TRACE(::testing::Message() << "split = " << split);
        streamwc::counter counter;
        counter.consume(sample.input.substr(0, split));
        counter.consume(sample.input.substr(split));
        expect_counts(counter, sample.expect);
    }
}

TEST_P(CounterSampleTest, ByteByByte) {
    const auto& sample = GetParam();
    streamwc::counter counter;

    for (std::size_t i = 0; i < sample.input.size(); ++i) {
        counter.consume(sample.input.substr(i, 1));
    }

    expect_counts(counter, sample.expect);
}

TEST_P(CounterSampleTest, EmptyChunksBetweenBytes) {
    const auto& sample = GetParam();
    streamwc::counter counter;

    counter.consume(std::string_view{});
    for (std::size_t i = 0; i < sample.input.size(); ++i) {
        counter.consume(sample.input.substr(i, 1));
        counter.consume(std::string_view{});
        counter.consume(sample.input.substr(i, 0));
    }
    counter.consume(std::string_view{});

    expect_counts(counter, sample.expect);
}

INSTANTIATE_TEST_SUITE_P(Contract, CounterSampleTest, ::testing::ValuesIn(k_samples),
    [](const ::testing::TestParamInfo<sample>& param) { return param.param.name; });

TEST(CounterStateTest, FreshCounterIsEmpty) {
    const streamwc::counter counter;
    expect_counts(counter, {0, 0, 0});
}

TEST(CounterStateTest, CountsDescribeEachPrefix) {
    streamwc::counter counter;

    counter.consume("ab");
    expect_counts(counter, {0, 1, 2});

    counter.consume("");
    expect_counts(counter, {0, 1, 2});

    counter.consume("cd");
    expect_counts(counter, {0, 1, 4});

    // Reading the result twice must not consume or reset anything.
    expect_counts(counter, {0, 1, 4});

    counter.consume("ef");
    expect_counts(counter, {0, 1, 6});

    counter.consume("\r");
    expect_counts(counter, {0, 1, 7});

    counter.consume("\nxy");
    expect_counts(counter, {1, 2, 10});

    counter.consume(" z");
    expect_counts(counter, {1, 3, 12});
}

TEST(CounterStateTest, CountersAreIndependent) {
    streamwc::counter a;
    streamwc::counter b;

    a.consume("hello");
    b.consume("\n\n");
    a.consume("world");
    b.consume("x");

    expect_counts(a, {0, 1, 10});
    expect_counts(b, {2, 1, 3});
}

TEST(CounterStateTest, LongWordAcrossManyChunks) {
    constexpr std::size_t chunk_size  = 4096;
    constexpr std::size_t repetitions = 1024;
    const std::string chunk(chunk_size, 'a');

    streamwc::counter counter;

    for (std::size_t i = 0; i < repetitions; ++i) {
        counter.consume(chunk);
    }

    constexpr std::uint64_t expected_bytes = chunk_size * repetitions;
    expect_counts(counter, {0, 1, expected_bytes});

    counter.consume("\n");
    counter.consume("b");
    expect_counts(counter, {1, 2, expected_bytes + 2});
}

TEST(CounterStateTest, RandomChunkBoundaries) {
    constexpr unsigned seed = 0xC0FFEE;
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> size_dist(0, 4096);
    std::uniform_int_distribution<int> byte_dist(0, 255);
    std::uniform_int_distribution<int> chunk_dist(1, 97);

    for (int trial = 0; trial < 128; ++trial) {
        SCOPED_TRACE(::testing::Message() << "seed = " << seed << ", trial = " << trial);

        const auto size = static_cast<std::size_t>(size_dist(rng));
        std::string input(size, '\0');

        for (auto& byte : input) {
            byte = static_cast<char>(byte_dist(rng));
        }

        // Compare whole-input processing with many different chunk boundaries.
        // The CLI differential test separately checks correctness against GNU
        // wc.
        streamwc::counter whole;
        whole.consume(input);
        const auto expected = whole.counts();

        streamwc::counter chunked;
        const std::string_view view(input);

        for (std::size_t offset = 0; offset < view.size();) {
            chunked.consume(std::string_view{});
            const auto part = view.substr(offset, static_cast<std::size_t>(chunk_dist(rng)));
            chunked.consume(part);
            offset += part.size();
        }

        chunked.consume(std::string_view{});
        expect_counts(chunked, {expected[0], expected[1], expected[2]});
    }
}

} // namespace
