#include <gtest/gtest.h>
#include "CoreKit/Utils/StringUtil.h"

using namespace CoreKit;

TEST(StringUtilTest, UnicodeConversion) {
    std::wstring originalWStr = L"안녕하세요, Hello, 123 !@#";
    std::string utf8Str = StringUtil::ToUtf8(originalWStr);
    
    EXPECT_FALSE(utf8Str.empty());
    
    std::wstring convertedBack = StringUtil::FromUtf8(utf8Str);
    EXPECT_TRUE(originalWStr == convertedBack);
}

TEST(StringUtilTest, SplitAndTrim) {
    std::string data = "  apple, banana , cherry  ";
    auto tokens = StringUtil::Split(data, ",");
    ASSERT_EQ(tokens.size(), 3);

    EXPECT_TRUE(StringUtil::Trim(tokens[0]) == "apple");
    EXPECT_TRUE(StringUtil::Trim(tokens[1]) == "banana");
    EXPECT_TRUE(StringUtil::Trim(tokens[2]) == "cherry");
}

TEST(StringUtilTest, CaseConversion) {
    std::string text = "Hello World 123!";
    EXPECT_TRUE(StringUtil::ToLower(text) == "hello world 123!");
    EXPECT_TRUE(StringUtil::ToUpper(text) == "HELLO WORLD 123!");
}
