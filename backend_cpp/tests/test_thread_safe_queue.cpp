#include <gtest/gtest.h>

#include "ThreadSafeQueue.hpp"

#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace searcher;

TEST(ThreadSafeQueueTest, PopsItemsInPushOrder) {
    ThreadSafeQueue<std::string> queue;
    queue.push("first");
    queue.push("second");
    queue.push("third");

    EXPECT_EQ(queue.pop(), std::optional<std::string>("first"));
    EXPECT_EQ(queue.pop(), std::optional<std::string>("second"));
    EXPECT_EQ(queue.pop(), std::optional<std::string>("third"));
}

TEST(ThreadSafeQueueTest, EmptyReflectsContent) {
    ThreadSafeQueue<int> queue;
    EXPECT_TRUE(queue.empty());

    queue.push(1);
    EXPECT_FALSE(queue.empty());

    queue.pop();
    EXPECT_TRUE(queue.empty());
}

TEST(ThreadSafeQueueTest, PopReturnsNulloptAfterStopOnEmptyQueue) {
    ThreadSafeQueue<int> queue;
    queue.stop();

    EXPECT_FALSE(queue.pop().has_value());
}

TEST(ThreadSafeQueueTest, RemainingItemsCanBePoppedAfterStop) {
    ThreadSafeQueue<int> queue;
    queue.push(1);
    queue.push(2);
    queue.stop();

    EXPECT_EQ(queue.pop(), std::optional<int>(1));
    EXPECT_EQ(queue.pop(), std::optional<int>(2));
    EXPECT_FALSE(queue.pop().has_value());
}

TEST(ThreadSafeQueueTest, SupportsMoveOnlyTypes) {
    ThreadSafeQueue<std::unique_ptr<int>> queue;
    queue.push(std::make_unique<int>(42));

    const auto item = queue.pop();

    ASSERT_TRUE(item.has_value());
    ASSERT_NE(*item, nullptr);
    EXPECT_EQ(**item, 42);
}

TEST(ThreadSafeQueueTest, StopReleasesAllConsumers) {
    ThreadSafeQueue<int> queue;
    std::atomic<int> finished{0};

    std::vector<std::thread> consumers;
    for (int i = 0; i < 4; ++i) {
        consumers.emplace_back([&queue, &finished]() {
            if (!queue.pop().has_value()) {
                ++finished;
            }
        });
    }

    queue.stop();
    for (auto& consumer : consumers) {
        consumer.join();
    }

    EXPECT_EQ(finished.load(), 4);
}

TEST(ThreadSafeQueueTest, EveryItemIsConsumedExactlyOnce) {
    constexpr int producerCount = 4;
    constexpr int consumerCount = 4;
    constexpr int itemsPerProducer = 1000;
    constexpr int totalItems = producerCount * itemsPerProducer;

    ThreadSafeQueue<int> queue;
    std::vector<std::atomic<int>> timesConsumed(totalItems);
    for (auto& count : timesConsumed) {
        count = 0;
    }

    std::vector<std::thread> consumers;
    for (int i = 0; i < consumerCount; ++i) {
        consumers.emplace_back([&queue, &timesConsumed]() {
            while (auto item = queue.pop()) {
                ++timesConsumed[*item];
            }
        });
    }

    std::vector<std::thread> producers;
    for (int p = 0; p < producerCount; ++p) {
        producers.emplace_back([&queue, p]() {
            for (int i = 0; i < itemsPerProducer; ++i) {
                queue.push(p * itemsPerProducer + i);
            }
        });
    }

    for (auto& producer : producers) {
        producer.join();
    }
    queue.stop();
    for (auto& consumer : consumers) {
        consumer.join();
    }

    for (int i = 0; i < totalItems; ++i) {
        EXPECT_EQ(timesConsumed[i].load(), 1) << "item: " << i;
    }
    EXPECT_TRUE(queue.empty());
}
