#include <gtest/gtest.h>
#include "CoreKit/System/SysInfo.h"
#include "CoreKit/System/ProcessInfo.h"

using namespace CoreKit;

TEST(SystemTest, SysInfoTest) {
    SysInfo sysInfo;
    EXPECT_TRUE(sysInfo.Init().IsOK());
    
    const SystemInfo& info = sysInfo.Get();
    EXPECT_FALSE(info.osVersion.empty());
    EXPECT_GT(info.cpuCores, 0u);
    EXPECT_GT(info.totalMemoryBytes, 0ull);
    
    std::string report = sysInfo.ToString();
    EXPECT_FALSE(report.empty());
    EXPECT_NE(report.find(info.osVersion), std::string::npos);
    
    sysInfo.Shutdown();
}

TEST(SystemTest, ProcessInfoTest) {
    ProcessInfo procInfo;
    EXPECT_TRUE(procInfo.Init().IsOK());
    
    ProcessSnapshot snap1 = procInfo.GetSnapshot();
    EXPECT_GT(snap1.pid, 0u);
    EXPECT_GE(snap1.memoryBytes, 0ull);
    
    procInfo.Shutdown();
}
