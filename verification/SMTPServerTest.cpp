#include <gtest/gtest.h>
#include "CoreKit/Network/Mail/SMTPServer.h"
#include "CoreKit/Network/Mail/SMTPClient.h"
#include <thread>
#include <chrono>
#include <atomic>
#include <mutex>
#include <condition_variable>

using namespace CoreKit;

// ── 기본 테스트 ─────────────────────────────────────────────────────

TEST(SMTPServerTest, InitShutdown) {
    SMTPServer server;
    EXPECT_TRUE(server.Init().IsOK());
    server.Shutdown();
}

TEST(SMTPServerTest, DoubleInit) {
    SMTPServer server;
    EXPECT_TRUE(server.Init().IsOK());
    EXPECT_TRUE(server.Init().IsOK());
    server.Shutdown();
}

TEST(SMTPServerTest, NotInitialized_ListenFails) {
    SMTPServer server;
    auto r = server.Listen(12525);
    EXPECT_TRUE(r.IsError());
}

TEST(SMTPServerTest, Listen_Stop) {
    SMTPServer server;
    EXPECT_TRUE(server.Init().IsOK());
    EXPECT_TRUE(server.Listen(12525).IsOK());
    EXPECT_TRUE(server.IsListening());
    EXPECT_EQ(server.GetPort(), 12525);
    server.Stop();
    EXPECT_FALSE(server.IsListening());
    server.Shutdown();
}

TEST(SMTPServerTest, SettersDoNotCrash) {
    SMTPServer server;
    EXPECT_TRUE(server.Init().IsOK());
    server.SetServerName("TestSMTP");
    server.SetMaxMessageSize(1024 * 1024);
    server.SetMailboxPath("./test_mailbox");
    server.SetOnMailReceived([](const MailMessage&) {});
    server.SetOnError([](const std::string&) {});
    server.Shutdown();
}

// ── 통합 테스트: SMTPServer + SMTPClient (로컬, 외부 의존성 0) ──────

TEST(SMTPServerTest, Integration_SendReceive) {
    const int PORT = 12526;

    // 수신 결과를 담을 변수
    std::mutex mtx;
    std::condition_variable cv;
    bool mailReceived = false;
    MailMessage receivedMsg;

    // ── 서버 설정 ──────────────────────────────────────────────────
    SMTPServer server;
    ASSERT_TRUE(server.Init().IsOK());
    server.SetServerName("TestSMTP");
    server.SetOnMailReceived([&](const MailMessage& msg)
    {
        std::lock_guard<std::mutex> lock(mtx);
        receivedMsg = msg;
        mailReceived = true;
        cv.notify_one();
    });
    ASSERT_TRUE(server.Listen(PORT).IsOK());

    // 서버가 준비될 시간
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // ── 클라이언트로 메일 발송 ──────────────────────────────────────
    SMTPClient client;
    ASSERT_TRUE(client.Init().IsOK());
    client.SetTimeout(5000);

    auto connResult = client.Connect("127.0.0.1", PORT);
    ASSERT_TRUE(connResult.IsOK()) << "Connect failed: "
        << (connResult.IsError() ? connResult.Error() : "");

    EXPECT_TRUE(client.IsConnected());

    // 메일 작성
    MailMessage sendMsg;
    sendMsg.from    = {"CoreKit Tester", "tester@corekit.local"};
    sendMsg.to      = {{"Receiver", "receiver@corekit.local"}};
    sendMsg.subject = "Integration Test";
    sendMsg.body    = "Hello from CoreKit SMTPClient!";

    auto sendResult = client.Send(sendMsg);
    EXPECT_TRUE(sendResult.IsOK()) << "Send failed: "
        << (sendResult.IsError() ? sendResult.Error() : "");

    client.Disconnect();
    client.Shutdown();

    // ── 수신 확인 ──────────────────────────────────────────────────
    {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait_for(lock, std::chrono::seconds(5), [&]{ return mailReceived; });
    }

    EXPECT_TRUE(mailReceived) << "Mail was not received within timeout";
    EXPECT_EQ(receivedMsg.from.address, "tester@corekit.local");
    EXPECT_EQ(receivedMsg.to.size(), 1u);
    EXPECT_EQ(receivedMsg.to[0].address, "receiver@corekit.local");
    EXPECT_EQ(receivedMsg.subject, "Integration Test");
    EXPECT_NE(receivedMsg.body.find("Hello from CoreKit"), std::string::npos);

    // ── 정리 ───────────────────────────────────────────────────────
    server.Stop();
    server.Shutdown();
}

// ── 통합 테스트: 한글 제목 왕복 ────────────────────────────────────

TEST(SMTPServerTest, Integration_UTF8Subject) {
    const int PORT = 12527;

    std::mutex mtx;
    std::condition_variable cv;
    bool mailReceived = false;
    MailMessage receivedMsg;

    SMTPServer server;
    ASSERT_TRUE(server.Init().IsOK());
    server.SetOnMailReceived([&](const MailMessage& msg)
    {
        std::lock_guard<std::mutex> lock(mtx);
        receivedMsg = msg;
        mailReceived = true;
        cv.notify_one();
    });
    ASSERT_TRUE(server.Listen(PORT).IsOK());
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    SMTPClient client;
    ASSERT_TRUE(client.Init().IsOK());
    client.SetTimeout(5000);
    ASSERT_TRUE(client.Connect("127.0.0.1", PORT).IsOK());

    MailMessage sendMsg;
    sendMsg.from    = {"보내는사람", "sender@corekit.local"};
    sendMsg.to      = {{"받는사람", "recv@corekit.local"}};
    sendMsg.subject = "한글 제목 테스트";
    sendMsg.body    = "한글 본문입니다.";

    EXPECT_TRUE(client.Send(sendMsg).IsOK());
    client.Disconnect();
    client.Shutdown();

    {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait_for(lock, std::chrono::seconds(5), [&]{ return mailReceived; });
    }

    EXPECT_TRUE(mailReceived);
    // UTF-8 Subject가 인코딩 → 디코딩 왕복 후 원본과 동일한지 확인
    EXPECT_EQ(receivedMsg.subject, "한글 제목 테스트");
    EXPECT_NE(receivedMsg.body.find("한글 본문"), std::string::npos);

    server.Stop();
    server.Shutdown();
}
