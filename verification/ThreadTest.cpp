#include <gtest/gtest.h>
#include "CoreKit/Thread/Timer.h"
#include <atomic>
#include <thread>
#include <chrono>

using namespace CoreKit;

TEST(ThreadTest, TimerScheduleOnce) {
    Timer timer;
    EXPECT_TRUE(timer.Init().IsOK());
    
    std::atomic<bool> triggered{false};
    timer.ScheduleOnce("TestTimer", 50, [&]() {
        triggered = true;
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_TRUE(triggered.load());
    
    timer.Shutdown();
}
