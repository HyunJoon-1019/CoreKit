#include <gtest/gtest.h>
#include <thread>
#include <atomic>
#include "CoreKit/Time/NTP.h"
#include "CoreKit/Watchdog/Watchdog.h"

using namespace CoreKit;

TEST(NTPTest, SyncInvalidHost) {
    NTP ntp;
    ASSERT_TRUE(ntp.Init().IsOK());

    // Connection should fail gracefully
    ntp.SetServer("invalid.ntp.never.exists.corekit.test", 123);
    auto res = ntp.Sync();
    EXPECT_FALSE(res.IsOK());

    ntp.Shutdown();
}

TEST(WatchdogTest, TimeoutTrigger) {
    Watchdog wd;
    ASSERT_TRUE(wd.Init().IsOK());

    std::atomic<bool> triggered = false;
    wd.SetOnTimeout([&](const std::string& name) {
        if (name == "TestThread") {
            triggered = true;
        }
    });

    // Register a thread with a very short timeout
    wd.RegisterThread("TestThread", 100); 
    wd.Heartbeat("TestThread");

    // Wait for the timeout to elapse (Watchdog checks every 500ms)
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    EXPECT_TRUE(triggered.load());

    wd.Shutdown();
}
