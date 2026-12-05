#include <gtest/gtest.h>
#include "CoreKit/Network/Mail/POP3Server.h"
#include "CoreKit/Network/Mail/IMAPServer.h"
#include "CoreKit/Network/Mail/MailReader.h"
#include "CoreKit/Network/Mail/SMTPServer.h"
#include "CoreKit/Network/Mail/SMTPClient.h"
#include <thread>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <mutex>
#include <condition_variable>

namespace fs = std::filesystem;
using namespace CoreKit;

// ── 테스트용 메일함 생성 헬퍼 ───────────────────────────────────
static void CreateTestMailbox(const std::string& dir, int count = 3)
{
    fs::create_directories(dir);
    for (int i = 1; i <= count; ++i)
    {
        MailMessage msg;
        msg.from    = {"Sender" + std::to_string(i), "sender" + std::to_string(i) + "@test.com"};
        msg.to      = {{"TestUser", "testuser@test.com"}};
        msg.subject = "Test Mail #" + std::to_string(i);
        msg.body    = "This is test mail number " + std::to_string(i);
        msg.date    = "Wed, 30 Apr 2026 12:00:00 +0000";
        msg.messageId = "<test" + std::to_string(i) + "@CoreKit>";

        std::ofstream ofs(dir + "/mail_" + std::to_string(i) + ".eml", std::ios::binary);
        ofs << msg.ToRFC2822();
    }
}

static void CleanupTestMailbox(const std::string& dir)
{
    fs::remove_all(dir);
}

// ════════════════════════════════════════════════════════════════
// POP3 Server Tests
// ════════════════════════════════════════════════════════════════

TEST(POP3ServerTest, InitShutdown) {
    POP3Server server;
    EXPECT_TRUE(server.Init().IsOK());
    server.Shutdown();
}

TEST(POP3ServerTest, Listen_Stop) {
    POP3Server server;
    ASSERT_TRUE(server.Init().IsOK());
    ASSERT_TRUE(server.Listen(13110).IsOK());
    EXPECT_TRUE(server.IsListening());
    EXPECT_EQ(server.GetPort(), 13110);
    server.Stop();
    EXPECT_FALSE(server.IsListening());
    server.Shutdown();
}

// ── POP3 통합 테스트: MailReader 자동 감지 + 메일 조회 ──────────

TEST(POP3ServerTest, Integration_MailReader_AutoDetect_POP3) {
    const int PORT = 13111;
    const std::string MAILBOX = "./test_pop3_mailbox";
    const std::string USER = "testuser@test.com";
    CreateTestMailbox(MAILBOX + "/" + USER, 3);

    // 서버 시작
    POP3Server server;
    ASSERT_TRUE(server.Init().IsOK());
    server.SetMailboxPath(MAILBOX);
    server.SetAuthCallback([&](const std::string& u, const std::string& p) { return u == USER; });
    ASSERT_TRUE(server.Listen(PORT).IsOK());
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // MailReader로 접속 (POP3 자동 감지)
    MailReader reader;
    ASSERT_TRUE(reader.Init().IsOK());
    reader.SetTimeout(5000);

    auto cr = reader.Connect("127.0.0.1", PORT);
    ASSERT_TRUE(cr.IsOK()) << (cr.IsError() ? cr.Error() : "");

    // 프로토콜 자동 감지 확인
    EXPECT_EQ(reader.GetDetectedProtocol(), MailProtocol::POP3);

    // 로그인
    ASSERT_TRUE(reader.Login(USER, "anypass").IsOK());

    // 상태 조회
    auto status = reader.GetStatus();
    ASSERT_TRUE(status.IsOK());
    EXPECT_EQ(status.Value().first, 3); // 3 mails

    // 메일 목록
    auto mails = reader.ListMails();
    ASSERT_TRUE(mails.IsOK());
    EXPECT_EQ(mails.Value().size(), 3u);

    // 메일 읽기
    auto msg = reader.FetchMail(1);
    ASSERT_TRUE(msg.IsOK());
    EXPECT_NE(msg.Value().subject.find("Test Mail"), std::string::npos);
    EXPECT_NE(msg.Value().body.find("test mail"), std::string::npos);

    // IMAP 전용 API는 POP3에서 에러
    auto folders = reader.ListFolders();
    EXPECT_TRUE(folders.IsError());

    reader.Disconnect();
    reader.Shutdown();
    server.Stop();
    server.Shutdown();
    CleanupTestMailbox(MAILBOX);
}

// ════════════════════════════════════════════════════════════════
// IMAP Server Tests
// ════════════════════════════════════════════════════════════════

TEST(IMAPServerTest, InitShutdown) {
    IMAPServer server;
    EXPECT_TRUE(server.Init().IsOK());
    server.Shutdown();
}

TEST(IMAPServerTest, Listen_Stop) {
    IMAPServer server;
    ASSERT_TRUE(server.Init().IsOK());
    ASSERT_TRUE(server.Listen(13143).IsOK());
    EXPECT_TRUE(server.IsListening());
    server.Stop();
    server.Shutdown();
}

// ── IMAP 통합 테스트: MailReader 자동 감지 + 폴더/검색 ──────────

TEST(IMAPServerTest, Integration_MailReader_AutoDetect_IMAP) {
    const int PORT = 13144;
    const std::string MAILBOX = "./test_imap_mailbox";
    const std::string USER = "imapuser@test.com";
    CreateTestMailbox(MAILBOX + "/" + USER, 3);

    // 서버 시작
    IMAPServer server;
    ASSERT_TRUE(server.Init().IsOK());
    server.SetMailboxPath(MAILBOX);
    server.SetAuthCallback([&](const std::string& u, const std::string& p) { return u == USER; });
    ASSERT_TRUE(server.Listen(PORT).IsOK());
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // MailReader로 접속 (IMAP 자동 감지)
    MailReader reader;
    ASSERT_TRUE(reader.Init().IsOK());
    reader.SetTimeout(5000);

    auto cr = reader.Connect("127.0.0.1", PORT);
    ASSERT_TRUE(cr.IsOK()) << (cr.IsError() ? cr.Error() : "");

    // 프로토콜 자동 감지 확인
    EXPECT_EQ(reader.GetDetectedProtocol(), MailProtocol::IMAP);

    // 로그인 (INBOX 자동 선택)
    ASSERT_TRUE(reader.Login(USER, "anypass").IsOK());

    // 메일 목록
    auto mails = reader.ListMails();
    ASSERT_TRUE(mails.IsOK());
    EXPECT_EQ(mails.Value().size(), 3u);

    // 메일 읽기
    auto msg = reader.FetchMail(1);
    ASSERT_TRUE(msg.IsOK());
    EXPECT_NE(msg.Value().body.find("test mail"), std::string::npos);

    // IMAP 전용: 폴더 목록
    auto folders = reader.ListFolders();
    ASSERT_TRUE(folders.IsOK());
    EXPECT_GE(folders.Value().size(), 1u); // 최소 INBOX

    // IMAP 전용: 검색
    auto search = reader.SearchMails("ALL");
    ASSERT_TRUE(search.IsOK());
    EXPECT_EQ(search.Value().size(), 3u);

    reader.Disconnect();
    reader.Shutdown();
    server.Stop();
    server.Shutdown();
    CleanupTestMailbox(MAILBOX);
}

// ════════════════════════════════════════════════════════════════
// 전체 메일 시스템 통합 테스트: SMTP 보내기 → POP3 읽기
// ════════════════════════════════════════════════════════════════

TEST(MailSystemTest, FullPipeline_SMTP_Send_POP3_Read) {
    const int SMTP_PORT = 13525;
    const int POP3_PORT = 13112;
    const std::string MAILBOX = "./test_full_mailbox";
    const std::string RCPT = "fulltest@corekit.local";

    fs::create_directories(MAILBOX + "/" + RCPT);

    // 수신 대기
    std::mutex mtx;
    std::condition_variable cv;
    bool received = false;

    // SMTP 서버 시작
    SMTPServer smtpServer;
    ASSERT_TRUE(smtpServer.Init().IsOK());
    smtpServer.SetMailboxPath(MAILBOX);
    smtpServer.SetOnMailReceived([&](const MailMessage&) {
        std::lock_guard<std::mutex> lock(mtx);
        received = true;
        cv.notify_one();
    });
    ASSERT_TRUE(smtpServer.Listen(SMTP_PORT).IsOK());

    // SMTP 클라이언트로 메일 전송
    SMTPClient smtpClient;
    ASSERT_TRUE(smtpClient.Init().IsOK());
    smtpClient.SetTimeout(5000);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    ASSERT_TRUE(smtpClient.Connect("127.0.0.1", SMTP_PORT).IsOK());

    MailMessage sendMsg;
    sendMsg.from    = {"Sender", "sender@corekit.local"};
    sendMsg.to      = {{"FullTest", RCPT}};
    sendMsg.subject = "Full Pipeline Test";
    sendMsg.body    = "End-to-end mail test!";
    ASSERT_TRUE(smtpClient.Send(sendMsg).IsOK());
    smtpClient.Disconnect();
    smtpClient.Shutdown();

    { std::unique_lock<std::mutex> lock(mtx);
      cv.wait_for(lock, std::chrono::seconds(3), [&]{ return received; }); }
    EXPECT_TRUE(received);

    // SMTP 서버 정지
    smtpServer.Stop();
    smtpServer.Shutdown();

    // POP3 서버로 수신된 메일 제공
    POP3Server pop3Server;
    ASSERT_TRUE(pop3Server.Init().IsOK());
    pop3Server.SetMailboxPath(MAILBOX);
    pop3Server.SetAuthCallback([&](auto& u, auto& p) { return u == RCPT; });
    ASSERT_TRUE(pop3Server.Listen(POP3_PORT).IsOK());
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // MailReader로 POP3 접속 → 메일 읽기
    MailReader reader;
    ASSERT_TRUE(reader.Init().IsOK());
    reader.SetTimeout(5000);
    ASSERT_TRUE(reader.Connect("127.0.0.1", POP3_PORT).IsOK());
    EXPECT_EQ(reader.GetDetectedProtocol(), MailProtocol::POP3);
    ASSERT_TRUE(reader.Login(RCPT, "pass").IsOK());

    auto status = reader.GetStatus();
    ASSERT_TRUE(status.IsOK());
    EXPECT_GE(status.Value().first, 1);

    auto msg = reader.FetchMail(1);
    ASSERT_TRUE(msg.IsOK());
    EXPECT_EQ(msg.Value().subject, "Full Pipeline Test");
    EXPECT_NE(msg.Value().body.find("End-to-end"), std::string::npos);

    reader.Disconnect();
    reader.Shutdown();
    pop3Server.Stop();
    pop3Server.Shutdown();
    CleanupTestMailbox(MAILBOX);
}
