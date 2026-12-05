#include <gtest/gtest.h>
#include <thread>
#include <atomic>
#include "CoreKit/Memory/MemoryMonitor.h"
#include "CoreKit/Crash/CrashDump.h"

using namespace CoreKit;

TEST(CrashDumpTest, InitAndShutdown) {
    CrashDump dump;
    // We only test that Init does not crash the environment
    auto res = dump.Init();
    EXPECT_TRUE(res.IsOK());
    
    dump.Shutdown();
}

TEST(MemoryMonitorTest, ThresholdCallback) {
    MemoryMonitor monitor;
    ASSERT_TRUE(monitor.Init().IsOK());

    std::atomic<bool> triggered = false;
    
    // Set extremely low threshold (1 MB = 1 * 1024 * 1024 bytes) to force trigger immediately
    monitor.SetWarningThreshold(1 * 1024 * 1024); 
    MemoryWarningCallback cb = [&](const MemorySnapshot& snapshot) {
        triggered = true;
    };
    monitor.SetOnWarning(cb);

    // Monitor checks periodically, so wait for it
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // Because any C++ test runner will consume > 1MB of memory, it should definitely trigger
    EXPECT_TRUE(triggered.load());

    monitor.Shutdown();
}
