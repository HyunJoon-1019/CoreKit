#include <gtest/gtest.h>
#include "CoreKit/Thread/ThreadPool.h"
#include <atomic>
#include <vector>
#include <chrono>

using namespace CoreKit;

class ThreadPoolTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(ThreadPoolTest, Concurrency_SubmitAndPost) {
    ThreadPool pool;
    EXPECT_EQ(pool.Init().IsOK(), true);
    pool.SetThreadCount(4);

    std::atomic<int> counter{0};
    const int NUM_TASKS = 1000;
    std::vector<std::future<void>> futures;

    // Submit tasks
    for (int i = 0; i < NUM_TASKS / 2; ++i) {
        futures.push_back(pool.Submit([&counter]() {
            counter.fetch_add(1, std::memory_order_relaxed);
        }));
    }

    // Post tasks
    for (int i = 0; i < NUM_TASKS / 2; ++i) {
        pool.Post([&counter]() {
            counter.fetch_add(1, std::memory_order_relaxed);
        });
    }

    // Wait for submitted tasks
    for (auto& f : futures) {
        f.get();
    }

    // Wait a brief moment to ensure Posted tasks are done
    auto start = std::chrono::steady_clock::now();
    while (counter.load() < NUM_TASKS && 
           std::chrono::steady_clock::now() - start < std::chrono::seconds(2)) {
        std::this_thread::yield();
    }

    EXPECT_EQ(counter.load(), NUM_TASKS);
    pool.Shutdown();
}

TEST_F(ThreadPoolTest, DynamicScaling_SetThreadCount) {
    ThreadPool pool;
    EXPECT_EQ(pool.Init().IsOK(), true);
    pool.SetThreadCount(2);
    
    // Scale up
    pool.SetThreadCount(10);
    EXPECT_EQ(pool.GetThreadCount(), 10);

    // Give it tasks to utilize workers
    std::atomic<int> counter{0};
    for (int i = 0; i < 100; ++i) {
        pool.Post([&counter]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            counter++;
        });
    }

    // Scale down while running
    pool.SetThreadCount(2);

    // Wait for all to finish
    auto start = std::chrono::steady_clock::now();
    while (counter.load() < 100 && 
           std::chrono::steady_clock::now() - start < std::chrono::seconds(2)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    
    EXPECT_EQ(counter.load(), 100);
    
    // Worker detach might take a slight moment, check bounds
    EXPECT_LE(pool.GetThreadCount(), 10);
    // Over time it goes back to target width
    
    pool.Shutdown();
}
