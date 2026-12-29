#include "ringBuffer.h"

#include <climits>
#include <deque>
#include <gtest/gtest.h>
#include <random>
#include <stdexcept>
#include <utility>

namespace {

using buffer = ring_buffer_lab::ring_buffer;

TEST(RingBufferInit, StartsEmpty) {
    const buffer b(3);
    EXPECT_EQ(b.capacity(), 3);
    EXPECT_EQ(b.size(), 0);
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferInit, CapacityOneIsValid) {
    const buffer b(1);
    EXPECT_EQ(b.capacity(), 1);
    EXPECT_EQ(b.size(), 0);
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferInit, RejectsZeroCapacity) {
    EXPECT_THROW((void)buffer(0), std::invalid_argument);
}

TEST(RingBufferFifo, EmptyReadDoesNotBreakNextWrite) {
    buffer b(2);
    EXPECT_THROW((void)b.read(), std::out_of_range);
    EXPECT_EQ(b.size(), 0);
    EXPECT_TRUE(b.empty());

    b.write(42);
    EXPECT_EQ(b.size(), 1);
    EXPECT_FALSE(b.empty());
    EXPECT_EQ(b.read(), 42);
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferFifo, ReadsInInsertionOrder) {
    buffer b(3);
    b.write(10);
    b.write(20);
    b.write(30);

    EXPECT_EQ(b.size(), 3);
    EXPECT_FALSE(b.empty());
    EXPECT_EQ(b.read(), 10);
    EXPECT_EQ(b.size(), 2);
    EXPECT_EQ(b.read(), 20);
    EXPECT_EQ(b.size(), 1);
    EXPECT_EQ(b.read(), 30);
    EXPECT_EQ(b.size(), 0);
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferFifo, PreservesZeroDuplicatesAndIntLimits) {
    buffer b(5);
    for (int x : {0, -1, -1, INT_MIN, INT_MAX}) {
        b.write(x);
    }
    for (int expected : {0, -1, -1, INT_MIN, INT_MAX}) {
        EXPECT_EQ(b.read(), expected);
    }
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferFifo, FullWritePreservesOrderAndAllowsRecovery) {
    buffer b(2);
    b.write(10);
    b.write(20);
    EXPECT_THROW(b.write(30), std::out_of_range);
    EXPECT_EQ(b.size(), 2);
    EXPECT_EQ(b.capacity(), 2);

    ASSERT_EQ(b.read(), 10);
    b.write(40);
    EXPECT_EQ(b.read(), 20);
    EXPECT_EQ(b.read(), 40);
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferFifo, CapacityOneSurvivesRepeatedFillAndDrain) {
    buffer b(1);
    for (int i = 0; i < 10; ++i) {
        SCOPED_TRACE(i);
        b.write(i);
        ASSERT_EQ(b.size(), 1);
        ASSERT_FALSE(b.empty());
        ASSERT_THROW(b.write(-1), std::out_of_range);
        ASSERT_EQ(b.read(), i);
        ASSERT_TRUE(b.empty());
        ASSERT_EQ(b.size(), 0);
    }
}

TEST(RingBufferFifo, HundredRotationsWithoutBecomingEmpty) {
    buffer b(3);
    b.write(0);
    b.write(1);

    // Между итерациями остаются два элемента. Всегда есть что читать.
    for (int i = 0; i < 300; ++i) {
        SCOPED_TRACE(i);
        b.write(i + 2);
        ASSERT_EQ(b.read(), i);
        ASSERT_EQ(b.size(), 2);
    }
    EXPECT_EQ(b.read(), 300);
    EXPECT_EQ(b.read(), 301);
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferFifo, ClearWhileWrappedAndReuse) {
    buffer b(3);
    b.write(1);
    b.write(2);
    b.write(3);
    ASSERT_EQ(b.read(), 1);
    b.write(4); // В очереди 2, 3, 4.
    ASSERT_EQ(b.read(), 2);

    b.clear();
    EXPECT_EQ(b.size(), 0);
    EXPECT_TRUE(b.empty());
    EXPECT_EQ(b.capacity(), 3);
    EXPECT_THROW((void)b.read(), std::out_of_range);
    b.clear();

    for (int x : {5, 6, 7}) {
        b.write(x);
    }
    for (int expected : {5, 6, 7}) {
        ASSERT_EQ(b.read(), expected);
    }
    EXPECT_TRUE(b.empty());
}

TEST(RingBufferFifo, TwoBuffersAreIndependent) {
    buffer a(1);
    buffer b(2);
    a.write(1);
    b.write(2);
    b.write(3);
    a.clear();
    EXPECT_TRUE(a.empty());
    EXPECT_EQ(b.size(), 2);
    EXPECT_EQ(b.read(), 2);
    EXPECT_EQ(b.read(), 3);
}

TEST(RingBufferModel, MatchesDequeFor10000Operations) {
    constexpr unsigned seed = 0xC0FFEEu;
    constexpr int capacity  = 7;
    std::mt19937 rng(seed);
    buffer b(capacity);
    std::deque<int> model;

    for (int step = 0; step < 10000; ++step) {
        const auto op   = rng() % 20;
        const int value = step - 5000;
        SCOPED_TRACE(::testing::Message() << "seed=" << seed << " step=" << step << " op="
                                          << (op < 10      ? "write"
                                                 : op < 19 ? "read"
                                                           : "clear")
                                          << " size_before=" << model.size());

        if (op < 10) {
            if (model.size() == capacity) {
                ASSERT_THROW(b.write(value), std::out_of_range);
            } else {
                ASSERT_NO_THROW(b.write(value));
                model.push_back(value);
            }
        } else if (op < 19) {
            if (model.empty()) {
                ASSERT_THROW((void)b.read(), std::out_of_range);
            } else {
                int result = 0;
                ASSERT_NO_THROW(result = b.read());
                ASSERT_EQ(result, model.front());
                model.pop_front();
            }
        } else {
            ASSERT_NO_THROW(b.clear());
            model.clear();
        }

        ASSERT_EQ(b.capacity(), capacity);
        ASSERT_EQ(b.size(), static_cast<int>(model.size()));
        ASSERT_EQ(b.empty(), model.empty());
    }

    while (!model.empty()) {
        ASSERT_EQ(b.read(), model.front());
        model.pop_front();
    }
    EXPECT_TRUE(b.empty());
    EXPECT_EQ(b.size(), 0);
}

// Не делаем предположений о содержимом источника после перемещения.
TEST(RingBufferMove, ConstructFromWrappedBuffer) {
    buffer src(3);
    src.write(10);
    src.write(20);
    src.write(30);
    ASSERT_EQ(src.read(), 10);
    ASSERT_EQ(src.read(), 20);
    src.write(40);

    buffer dst(std::move(src));
    ASSERT_EQ(dst.capacity(), 3);
    ASSERT_EQ(dst.size(), 2);
    dst.write(50);
    EXPECT_EQ(dst.read(), 30);
    EXPECT_EQ(dst.read(), 40);
    EXPECT_EQ(dst.read(), 50);
    EXPECT_TRUE(dst.empty());
}

TEST(RingBufferMove, AssignToNonemptyBufferAndOutliveSource) {
    buffer dst(1);
    dst.write(99);
    {
        buffer src(2);
        src.write(7);
        src.write(8);
        dst = std::move(src);
    }
    ASSERT_EQ(dst.capacity(), 2);
    ASSERT_EQ(dst.size(), 2);
    EXPECT_EQ(dst.read(), 7);
    EXPECT_EQ(dst.read(), 8);
    EXPECT_TRUE(dst.empty());
    dst.write(9);
    EXPECT_EQ(dst.read(), 9);
}

} // namespace
