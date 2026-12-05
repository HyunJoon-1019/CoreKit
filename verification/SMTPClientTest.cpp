#include <gtest/gtest.h>
#include "CoreKit/Network/Mail/MailMessage.h"
#include "CoreKit/Network/Mail/SMTPClient.h"
#include <string>

using namespace CoreKit;

// ── MailMessage 테스트 ──────────────────────────────────────────────

TEST(SMTPClientTest, MailAddress_ToRFC2822_WithName) {
    MailAddress addr{"홍길동", "hong@example.com"};
    std::string result = addr.ToRFC2822();
    EXPECT_NE(result.find("hong@example.com"), std::string::npos);
    EXPECT_NE(result.find("홍길동"), std::string::npos);
}

TEST(SMTPClientTest, MailAddress_ToRFC2822_NoName) {
    MailAddress addr{"", "test@example.com"};
    EXPECT_EQ(addr.ToRFC2822(), "<test@example.com>");
}

TEST(SMTPClientTest, MailMessage_ToRFC2822_BasicFields) {
    MailMessage msg;
    msg.from    = {"Sender", "sender@test.com"};
    msg.to      = {{"Receiver", "recv@test.com"}};
    msg.subject = "Hello World";
    msg.body    = "This is a test.";
    msg.date    = "Wed, 30 Apr 2026 12:00:00 +0000";
    msg.messageId = "<test123@CoreKit>";

    std::string raw = msg.ToRFC2822();
    EXPECT_NE(raw.find("From:"), std::string::npos);
    EXPECT_NE(raw.find("To:"), std::string::npos);
    EXPECT_NE(raw.find("Subject: Hello World"), std::string::npos);
    EXPECT_NE(raw.find("This is a test."), std::string::npos);
    EXPECT_NE(raw.find("text/plain"), std::string::npos);
}

TEST(SMTPClientTest, MailMessage_ToRFC2822_HTML) {
    MailMessage msg;
    msg.from    = {"", "sender@test.com"};
    msg.to      = {{"", "recv@test.com"}};
    msg.subject = "HTML Test";
    msg.body    = "<h1>Hello</h1>";
    msg.isHTML  = true;

    std::string raw = msg.ToRFC2822();
    EXPECT_NE(raw.find("text/html"), std::string::npos);
}

TEST(SMTPClientTest, MailMessage_ToRFC2822_UTF8Subject) {
    MailMessage msg;
    msg.from    = {"", "sender@test.com"};
    msg.to      = {{"", "recv@test.com"}};
    msg.subject = "한글 제목 테스트";
    msg.body    = "body";

    std::string raw = msg.ToRFC2822();
    // UTF-8 Subject는 RFC 2047 Base64 인코딩
    EXPECT_NE(raw.find("=?UTF-8?B?"), std::string::npos);
}

TEST(SMTPClientTest, MailMessage_ParseFromRaw_RoundTrip) {
    MailMessage original;
    original.from    = {"Tester", "tester@example.com"};
    original.to      = {{"Receiver", "recv@example.com"}};
    original.subject = "Round Trip Test";
    original.body    = "Hello, this is a round-trip test!";
    original.date    = "Wed, 30 Apr 2026 12:00:00 +0000";
    original.messageId = "<roundtrip@CoreKit>";

    std::string raw = original.ToRFC2822();

    auto parsed = MailMessage::ParseFromRaw(raw);
    ASSERT_TRUE(parsed.IsOK());

    EXPECT_EQ(parsed.Value().from.address, "tester@example.com");
    EXPECT_EQ(parsed.Value().to.size(), 1u);
    EXPECT_EQ(parsed.Value().to[0].address, "recv@example.com");
    EXPECT_EQ(parsed.Value().subject, "Round Trip Test");
    EXPECT_NE(parsed.Value().body.find("round-trip test"), std::string::npos);
}

TEST(SMTPClientTest, MailMessage_ParseFromRaw_Empty) {
    auto r = MailMessage::ParseFromRaw("");
    EXPECT_TRUE(r.IsError());
}

TEST(SMTPClientTest, MailMessage_ParseFromRaw_MultipleRecipients) {
    std::string raw = "From: <a@x.com>\r\nTo: <b@x.com>, <c@x.com>\r\nSubject: Multi\r\n\r\nBody";
    auto parsed = MailMessage::ParseFromRaw(raw);
    ASSERT_TRUE(parsed.IsOK());
    EXPECT_EQ(parsed.Value().to.size(), 2u);
}

// ── SMTPClient 기본 테스트 ──────────────────────────────────────────

TEST(SMTPClientTest, InitShutdown) {
    SMTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.Shutdown();
}

TEST(SMTPClientTest, DoubleInit) {
    SMTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    EXPECT_TRUE(client.Init().IsOK());
    client.Shutdown();
}

TEST(SMTPClientTest, NotInitialized_ConnectFails) {
    SMTPClient client;
    auto r = client.Connect("localhost", 25);
    EXPECT_TRUE(r.IsError());
}

TEST(SMTPClientTest, SettersDoNotCrash) {
    SMTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetTimeout(5000);
    client.SetHelloName("TestAgent");
    client.SetSecurityMode(SecurityMode::Plain);
    client.SetVerifyCertificate(false);
    client.SetOnError([](const std::string&) {});
    client.Shutdown();
}

TEST(SMTPClientTest, Connect_InvalidHost) {
    SMTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetTimeout(2000);
    auto r = client.Connect("this-host-does-not-exist.invalid", 25);
    EXPECT_TRUE(r.IsError());
    client.Shutdown();
}
