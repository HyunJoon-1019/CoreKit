#include <gtest/gtest.h>
#include "CoreKit/Time/TimeUtil.h"

using namespace CoreKit;

TEST(TimeUtilTest, BasicTimeFunctions) {
    TimeUtil timeUtil;
    EXPECT_TRUE(timeUtil.Init().IsOK());
    
    std::string nowStr = TimeUtil::NowFormatted();
    EXPECT_FALSE(nowStr.empty());
    
    std::string logTime = TimeUtil::NowForLog();
    EXPECT_FALSE(logTime.empty());
    
    uint64_t ms = TimeUtil::NowMilliseconds();
    EXPECT_GT(ms, 0ull);
    
    timeUtil.Shutdown();
}
