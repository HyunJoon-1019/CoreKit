#include <gtest/gtest.h>
#include "CoreKit/Config/Config.h"
#include "CoreKit/Logging/Logger.h"

using namespace CoreKit;

TEST(ConfigTest, BasicSetGet) {
    Config cfg;
    EXPECT_TRUE(cfg.Init().IsOK());
    
    cfg.Set("Default", "Path", "/usr/bin");
    cfg.Set("Default", "Port", "8080");
    
    EXPECT_STREQ(cfg.GetString("Default", "Path", "").c_str(), "/usr/bin");
    EXPECT_EQ(cfg.GetInt("Default", "Port", 0), 8080);
    
    cfg.Shutdown();
}

TEST(LoggerTest, BasicLog) {
    Logger logger;
    EXPECT_TRUE(logger.Init().IsOK());
    
    bool callbackHit = false;
    logger.SetOnLog([&](LogLevel level, const std::string& msg) {
        if (msg.find("Test message") != std::string::npos) {
            callbackHit = true;
        }
    });
    
    logger.Info("Test message");
    
    logger.Shutdown();
    EXPECT_TRUE(callbackHit);
}
