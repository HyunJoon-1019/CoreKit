#include <gtest/gtest.h>
#include "CoreKit/Utils/Result.h"

using namespace CoreKit;

TEST(ResultTest, SuccessAndErrorVoid) {
    Result<void> resSuccess = Result<void>::Success();
    EXPECT_TRUE(resSuccess.IsOK());
    EXPECT_FALSE(resSuccess.IsError());
    
    Result<void> resError("failed connection");
    EXPECT_FALSE(resError.IsOK());
    EXPECT_TRUE(resError.IsError());
    EXPECT_STREQ(resError.Error().c_str(), "failed connection");
}

TEST(ResultTest, SuccessAndErrorValue) {
    Result<int> resSuccess(42);
    EXPECT_TRUE(resSuccess.IsOK());
    EXPECT_EQ(resSuccess.Value(), 42);
    EXPECT_EQ(resSuccess.ValueOr(0), 42);
    
    Result<int> resError("invalid input");
    EXPECT_FALSE(resError.IsOK());
    EXPECT_TRUE(resError.IsError());
    EXPECT_STREQ(resError.Error().c_str(), "invalid input");
    EXPECT_EQ(resError.ValueOr(0), 0);
}
