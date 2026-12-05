#include <gtest/gtest.h>
#include "CoreKit/Utils/JsonUtil.h"

using namespace CoreKit;

// ── Stringify ──────────────────────────────────────────────────────────────

TEST(JsonUtilTest, Stringify_Simple)
{
    auto json = JsonUtil::Stringify({{"key", "value"}, {"foo", "bar"}});
    EXPECT_TRUE(JsonUtil::IsValid(json));

    auto r = JsonUtil::GetString(json, "key");
    ASSERT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value(), "value");
}

TEST(JsonUtilTest, Stringify_Pretty)
{
    auto json = JsonUtil::Stringify({{"a", "1"}}, /*pretty=*/true);
    EXPECT_NE(json.find('\n'), std::string::npos);
}

TEST(JsonUtilTest, Stringify_Empty)
{
    auto json = JsonUtil::Stringify({});
    EXPECT_EQ(json, "{}");
}

// ── ParseFlat ─────────────────────────────────────────────────────────────

TEST(JsonUtilTest, ParseFlat_StringValues)
{
    std::string src = R"({"name":"Alice","city":"Seoul"})";
    auto r = JsonUtil::ParseFlat(src);
    ASSERT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value().at("name"), "Alice");
    EXPECT_EQ(r.Value().at("city"), "Seoul");
}

TEST(JsonUtilTest, ParseFlat_NonStringDumped)
{
    std::string src = R"({"count":42,"flag":true})";
    auto r = JsonUtil::ParseFlat(src);
    ASSERT_TRUE(r.IsOK());
    // Non-string values are serialized via dump()
    EXPECT_EQ(r.Value().at("count"), "42");
    EXPECT_EQ(r.Value().at("flag"), "true");
}

TEST(JsonUtilTest, ParseFlat_NotObject)
{
    auto r = JsonUtil::ParseFlat(R"([1,2,3])");
    EXPECT_FALSE(r.IsOK());
}

TEST(JsonUtilTest, ParseFlat_InvalidJson)
{
    auto r = JsonUtil::ParseFlat("not json");
    EXPECT_FALSE(r.IsOK());
}

// ── GetString ─────────────────────────────────────────────────────────────

TEST(JsonUtilTest, GetString_Found)
{
    auto r = JsonUtil::GetString(R"({"x":"hello"})", "x");
    ASSERT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value(), "hello");
}

TEST(JsonUtilTest, GetString_KeyMissing)
{
    auto r = JsonUtil::GetString(R"({"x":"hello"})", "y");
    EXPECT_FALSE(r.IsOK());
}

TEST(JsonUtilTest, GetString_WrongType)
{
    auto r = JsonUtil::GetString(R"({"x":123})", "x");
    EXPECT_FALSE(r.IsOK());
}

// ── GetInt ────────────────────────────────────────────────────────────────

TEST(JsonUtilTest, GetInt_Found)
{
    auto r = JsonUtil::GetInt(R"({"n":42})", "n");
    ASSERT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value(), 42);
}

TEST(JsonUtilTest, GetInt_KeyMissing)
{
    auto r = JsonUtil::GetInt(R"({"n":42})", "m");
    EXPECT_FALSE(r.IsOK());
}

TEST(JsonUtilTest, GetInt_WrongType)
{
    auto r = JsonUtil::GetInt(R"({"n":"42"})", "n");
    EXPECT_FALSE(r.IsOK());
}

// ── GetBool ───────────────────────────────────────────────────────────────

TEST(JsonUtilTest, GetBool_True)
{
    auto r = JsonUtil::GetBool(R"({"flag":true})", "flag");
    ASSERT_TRUE(r.IsOK());
    EXPECT_TRUE(r.Value());
}

TEST(JsonUtilTest, GetBool_False)
{
    auto r = JsonUtil::GetBool(R"({"flag":false})", "flag");
    ASSERT_TRUE(r.IsOK());
    EXPECT_FALSE(r.Value());
}

TEST(JsonUtilTest, GetBool_KeyMissing)
{
    auto r = JsonUtil::GetBool(R"({"flag":true})", "other");
    EXPECT_FALSE(r.IsOK());
}

// ── ParseErrorMessage ─────────────────────────────────────────────────────

TEST(JsonUtilTest, ParseErrorMessage_ErrorKey)
{
    auto msg = JsonUtil::ParseErrorMessage(R"({"error":"something went wrong"})");
    EXPECT_EQ(msg, "something went wrong");
}

TEST(JsonUtilTest, ParseErrorMessage_MessageKey)
{
    auto msg = JsonUtil::ParseErrorMessage(R"({"message":"bad request"})");
    EXPECT_EQ(msg, "bad request");
}

TEST(JsonUtilTest, ParseErrorMessage_MsgKey)
{
    auto msg = JsonUtil::ParseErrorMessage(R"({"msg":"not found"})");
    EXPECT_EQ(msg, "not found");
}

TEST(JsonUtilTest, ParseErrorMessage_Fallback)
{
    auto msg = JsonUtil::ParseErrorMessage(R"({"code":404})", "fallback text");
    EXPECT_EQ(msg, "fallback text");
}

TEST(JsonUtilTest, ParseErrorMessage_InvalidJson)
{
    auto msg = JsonUtil::ParseErrorMessage("not json", "default");
    EXPECT_EQ(msg, "default");
}

// ── GetNestedString ───────────────────────────────────────────────────────

TEST(JsonUtilTest, GetNestedString_TwoLevels)
{
    std::string src = R"({"outer":{"inner":"value"}})";
    auto r = JsonUtil::GetNestedString(src, {"outer", "inner"});
    ASSERT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value(), "value");
}

TEST(JsonUtilTest, GetNestedString_ThreeLevels)
{
    std::string src = R"({"a":{"b":{"c":"deep"}}})";
    auto r = JsonUtil::GetNestedString(src, {"a", "b", "c"});
    ASSERT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value(), "deep");
}

TEST(JsonUtilTest, GetNestedString_KeyMissing)
{
    std::string src = R"({"a":{"b":"val"}})";
    auto r = JsonUtil::GetNestedString(src, {"a", "x"});
    EXPECT_FALSE(r.IsOK());
}

TEST(JsonUtilTest, GetNestedString_IntermediateNotObject)
{
    std::string src = R"({"a":"not_object"})";
    auto r = JsonUtil::GetNestedString(src, {"a", "b"});
    EXPECT_FALSE(r.IsOK());
}

TEST(JsonUtilTest, GetNestedString_WrongType)
{
    std::string src = R"({"a":{"b":99}})";
    auto r = JsonUtil::GetNestedString(src, {"a", "b"});
    EXPECT_FALSE(r.IsOK());
}

TEST(JsonUtilTest, GetNestedString_SingleKey)
{
    std::string src = R"({"key":"flat"})";
    auto r = JsonUtil::GetNestedString(src, {"key"});
    ASSERT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value(), "flat");
}

// ── IsValid ───────────────────────────────────────────────────────────────

TEST(JsonUtilTest, IsValid_Valid)
{
    EXPECT_TRUE(JsonUtil::IsValid(R"({"a":1})"));
    EXPECT_TRUE(JsonUtil::IsValid(R"([1,2,3])"));
    EXPECT_TRUE(JsonUtil::IsValid("null"));
}

TEST(JsonUtilTest, IsValid_Invalid)
{
    EXPECT_FALSE(JsonUtil::IsValid("not json"));
    EXPECT_FALSE(JsonUtil::IsValid("{bad}"));
    EXPECT_FALSE(JsonUtil::IsValid(""));
}

// ── ToBytes / FromBytes ───────────────────────────────────────────────────

TEST(JsonUtilTest, ToFromBytes_RoundTrip)
{
    std::string src = R"({"x":"y"})";
    auto bytes = JsonUtil::ToBytes(src);
    EXPECT_EQ(bytes.size(), src.size());
    EXPECT_EQ(JsonUtil::FromBytes(bytes), src);
}
