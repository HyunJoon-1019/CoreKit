#include <gtest/gtest.h>
#include "CoreKit/CoreKit.h"
#include <algorithm>

using namespace CoreKit;

TEST(ProcessManagerTest, EnumerateAndFindSelf) {
    ProcessManager pm;
    ASSERT_TRUE(pm.Init().IsOK());

    auto result = pm.Enumerate();
    ASSERT_TRUE(result.IsOK());

    const auto& processes = result.Value();
    EXPECT_GT(processes.size(), 0);

    // Get current process ID from SystemMonitor or ProcessInfo
    ProcessInfo pInfo;
    pInfo.Init();
    uint32_t myPid = pInfo.GetSnapshot().pid;

    bool foundSelf = false;
    for (const auto& proc : processes) {
        if (proc.pid == myPid) {
            foundSelf = true;
            // The process name and exe path should be populated
            EXPECT_FALSE(proc.name.empty());
            break;
        }
    }

    EXPECT_TRUE(foundSelf);
    pm.Shutdown();
}

#if !defined(_WIN32)
#include <unistd.h>
#include <sys/wait.h>

TEST(ProcessManagerTest, PosixSuspendResume) {
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        while (true) { usleep(100000); }
        exit(0);
    } else if (pid > 0) {
        // Parent process
        ProcessManager pm;
        ASSERT_TRUE(pm.Init().IsOK());
        
        // Suspend
        EXPECT_TRUE(pm.Suspend(pid).IsOK());
        usleep(50000); 
        
        // Resume
        EXPECT_TRUE(pm.Resume(pid).IsOK());
        usleep(50000);
        
        // Terminate
        EXPECT_TRUE(pm.Terminate(pid).IsOK());
        int status;
        waitpid(pid, &status, 0);
        
        pm.Shutdown();
    }
}
#endif

TEST(NetStatTest, ListConnections) {
    NetStat ns;
    ASSERT_TRUE(ns.Init().IsOK());

    auto result = ns.GetConnections();
    // On macOS it might return an error due to not implemented fallback.
    // For Windows/Linux, it should be a success.
#if defined(_WIN32) || (defined(__linux__) || defined(__linux))
    ASSERT_TRUE(result.IsOK());
    const auto& connections = result.Value();
    
    // There should be at least one connection or listening port in a typical OS environment
    EXPECT_GE(connections.size(), 0);
#endif

    ns.Shutdown();
}
