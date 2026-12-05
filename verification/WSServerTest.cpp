#include <gtest/gtest.h>
#include "CoreKit/Network/WSServer.h"
#include "CoreKit/Network/WSClient.h"
#include <thread>
#include <chrono>
#include <atomic>
#include <string>

using namespace CoreKit;

// ─────────────────────────────────────────────────────────────────────────────
// WSServer 기본 단위 테스트
// 실제 소켓 통신이 필요한 통합 테스트는 WSServer + WSClient를 로컬에서 함께 구동합니다.
// ─────────────────────────────────────────────────────────────────────────────

// ── 생명주기 ──────────────────────────────────────────────────────────────────

TEST(WSServerTest, InitAndShutdown)
{
    WSServer srv;
    EXPECT_TRUE(srv.Init().IsOK());
    EXPECT_FALSE(srv.IsListening());
    srv.Shutdown();
}

TEST(WSServerTest, DoubleInitIsOK)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    EXPECT_TRUE(srv.Init().IsOK());
    srv.Shutdown();
}

TEST(WSServerTest, ShutdownWithoutInitIsOK)
{
    WSServer srv;
    srv.Shutdown();
    SUCCEED();
}

TEST(WSServerTest, StopWithoutListenIsOK)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    srv.Stop();  // Listen 없이 Stop 호출
    SUCCEED();
}

// ── Listen / Stop ─────────────────────────────────────────────────────────────

TEST(WSServerTest, ListenAndStop)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    ASSERT_TRUE(srv.Listen(0).IsOK());  // port 0 = OS 자동 할당
    EXPECT_TRUE(srv.IsListening());
    EXPECT_GT(srv.GetPort(), 0u);
    srv.Stop();
    EXPECT_FALSE(srv.IsListening());
}

TEST(WSServerTest, DoubleListenReturnsError)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    ASSERT_TRUE(srv.Listen(0).IsOK());
    EXPECT_FALSE(srv.Listen(0).IsOK());  // 이미 리슨 중
    srv.Stop();
}

TEST(WSServerTest, GetPortAfterListen)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    ASSERT_TRUE(srv.Listen(0).IsOK());
    EXPECT_NE(srv.GetPort(), 0u);
    srv.Stop();
}

TEST(WSServerTest, GetPortBeforeListen_ReturnsZero)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    EXPECT_EQ(srv.GetPort(), 0u);
}

// ── 미초기화 상태 에러 처리 ───────────────────────────────────────────────────

TEST(WSServerTest, ListenWithoutInit_ReturnsError)
{
    WSServer srv;
    EXPECT_FALSE(srv.Listen(0).IsOK());
}

TEST(WSServerTest, SendWithoutInit_ReturnsError)
{
    WSServer srv;
    EXPECT_FALSE(srv.SendText(1, "hello").IsOK());
    const uint8_t data[] = {0x01};
    EXPECT_FALSE(srv.SendBinary(1, data, 1).IsOK());
}

TEST(WSServerTest, PingWithoutInit_ReturnsError)
{
    WSServer srv;
    EXPECT_FALSE(srv.Ping(1).IsOK());
}

TEST(WSServerTest, SessionCountWithoutInit_ReturnsZero)
{
    WSServer srv;
    EXPECT_EQ(srv.GetSessionCount(), 0u);
    EXPECT_TRUE(srv.GetSessionIds().empty());
    EXPECT_TRUE(srv.GetRemoteIp(1).empty());
}

// ── 콜백 설정 ──────────────────────────────────────────────────────────────────

TEST(WSServerTest, SetCallbacks_NoCrash)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());

    srv.SetOnConnected   ([](uint64_t, const std::string&) {});
    srv.SetOnDisconnected([](uint64_t, int, const std::string&) {});
    srv.SetOnMessage     ([](uint64_t, bool, const uint8_t*, size_t) {});
    srv.SetOnError       ([](const std::string&) {});
    SUCCEED();
}

TEST(WSServerTest, SetCallbacks_BeforeInit_NoCrash)
{
    WSServer srv;
    // Init 없이 콜백 설정 — null check이 있어야 함
    srv.SetOnConnected   ([](uint64_t, const std::string&) {});
    srv.SetOnDisconnected([](uint64_t, int, const std::string&) {});
    srv.SetOnMessage     ([](uint64_t, bool, const uint8_t*, size_t) {});
    srv.SetOnError       ([](const std::string&) {});
    SUCCEED();
}

// ── TLS 미설정 WSS Listen 실패 ────────────────────────────────────────────────

TEST(WSServerTest, ListenTLS_WithoutCert_ReturnsError)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    // 인증서 없이 TLS 모드로 Listen 시도
    EXPECT_FALSE(srv.Listen(0, /*tls=*/true).IsOK());
}

// ── 다중 인스턴스 독립성 ────────────────────────────────────────────────────

TEST(WSServerTest, MultipleInstancesAreIndependent)
{
    WSServer srv1, srv2;
    ASSERT_TRUE(srv1.Init().IsOK());
    ASSERT_TRUE(srv2.Init().IsOK());

    ASSERT_TRUE(srv1.Listen(0).IsOK());
    ASSERT_TRUE(srv2.Listen(0).IsOK());

    EXPECT_NE(srv1.GetPort(), srv2.GetPort());

    srv1.Stop();
    srv2.Stop();
}

// ── 통합: WSServer + WSClient 로컬 에코 테스트 ────────────────────────────────

TEST(WSServerTest, EchoServer_TextMessage)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());

    // 수신 메시지를 그대로 에코
    srv.SetOnMessage([&srv](uint64_t id, bool bin, const uint8_t* d, size_t n) {
        if (!bin)
            srv.SendText(id, std::string(reinterpret_cast<const char*>(d), n));
        else
            srv.SendBinary(id, d, n);
    });

    ASSERT_TRUE(srv.Listen(0).IsOK());
    uint16_t port = srv.GetPort();

    WSClient cli;
    ASSERT_TRUE(cli.Init().IsOK());

    std::atomic<bool> gotMsg{false};
    std::string       received;
    cli.SetOnMessage([&](bool /*bin*/, const uint8_t* d, size_t n) {
        received.assign(reinterpret_cast<const char*>(d), n);
        gotMsg = true;
    });

    std::string url = "ws://127.0.0.1:" + std::to_string(port) + "/";
    ASSERT_TRUE(cli.Connect(url).IsOK());

    cli.SendText("Hello WSServer");

    // 에코 응답 대기 (최대 2초)
    for (int i = 0; i < 200 && !gotMsg; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    EXPECT_TRUE(gotMsg.load());
    EXPECT_EQ(received, "Hello WSServer");

    cli.Disconnect();
    srv.Stop();
}

TEST(WSServerTest, EchoServer_BinaryMessage)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());

    srv.SetOnMessage([&srv](uint64_t id, bool bin, const uint8_t* d, size_t n) {
        srv.SendBinary(id, d, n);
    });
    ASSERT_TRUE(srv.Listen(0).IsOK());

    WSClient cli;
    ASSERT_TRUE(cli.Init().IsOK());

    std::atomic<bool> gotMsg{false};
    std::vector<uint8_t> received;
    cli.SetOnMessage([&](bool /*bin*/, const uint8_t* d, size_t n) {
        received.assign(d, d + n);
        gotMsg = true;
    });

    std::string url = "ws://127.0.0.1:" + std::to_string(srv.GetPort()) + "/";
    ASSERT_TRUE(cli.Connect(url).IsOK());

    const uint8_t payload[] = {0xDE, 0xAD, 0xBE, 0xEF};
    cli.SendBinary(payload, sizeof(payload));

    for (int i = 0; i < 200 && !gotMsg; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    EXPECT_TRUE(gotMsg.load());
    ASSERT_EQ(received.size(), 4u);
    EXPECT_EQ(received[0], 0xDE);
    EXPECT_EQ(received[3], 0xEF);

    cli.Disconnect();
    srv.Stop();
}

TEST(WSServerTest, Broadcast_MultipleClients)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    ASSERT_TRUE(srv.Listen(0).IsOK());

    WSClient cli1, cli2;
    ASSERT_TRUE(cli1.Init().IsOK());
    ASSERT_TRUE(cli2.Init().IsOK());

    std::atomic<int> cli1Cnt{0}, cli2Cnt{0};
    cli1.SetOnMessage([&](bool, const uint8_t*, size_t) { ++cli1Cnt; });
    cli2.SetOnMessage([&](bool, const uint8_t*, size_t) { ++cli2Cnt; });

    std::string url = "ws://127.0.0.1:" + std::to_string(srv.GetPort()) + "/";
    ASSERT_TRUE(cli1.Connect(url).IsOK());
    ASSERT_TRUE(cli2.Connect(url).IsOK());

    // 두 클라이언트가 연결될 때까지 최대 1초 대기
    for (int i = 0; i < 100 && srv.GetSessionCount() < 2; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    EXPECT_EQ(srv.GetSessionCount(), 2u);

    srv.BroadcastText("broadcast");

    for (int i = 0; i < 200 && (cli1Cnt == 0 || cli2Cnt == 0); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    EXPECT_GT(cli1Cnt.load(), 0);
    EXPECT_GT(cli2Cnt.load(), 0);

    cli1.Disconnect();
    cli2.Disconnect();
    srv.Stop();
}

TEST(WSServerTest, Kick_DisconnectsClient)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());

    std::atomic<uint64_t> connectedId{0};
    srv.SetOnConnected([&](uint64_t id, const std::string&) {
        connectedId = id;
    });

    ASSERT_TRUE(srv.Listen(0).IsOK());

    WSClient cli;
    ASSERT_TRUE(cli.Init().IsOK());

    std::atomic<bool> gotDisconnect{false};
    cli.SetOnDisconnected([&](int, const std::string&) { gotDisconnect = true; });

    std::string url = "ws://127.0.0.1:" + std::to_string(srv.GetPort()) + "/";
    ASSERT_TRUE(cli.Connect(url).IsOK());

    // 연결 ID 확인될 때까지 대기
    for (int i = 0; i < 100 && connectedId == 0; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    EXPECT_NE(connectedId.load(), 0u);
    srv.Kick(connectedId, 1001, "Server kicked");

    // 클라이언트 disconnect 콜백 대기
    for (int i = 0; i < 200 && !gotDisconnect; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    EXPECT_TRUE(gotDisconnect.load());

    cli.Shutdown();
    srv.Stop();
}

TEST(WSServerTest, GetSessionIds_ReturnsConnectedSessions)
{
    WSServer srv;
    ASSERT_TRUE(srv.Init().IsOK());
    ASSERT_TRUE(srv.Listen(0).IsOK());

    WSClient cli;
    ASSERT_TRUE(cli.Init().IsOK());

    std::string url = "ws://127.0.0.1:" + std::to_string(srv.GetPort()) + "/";
    ASSERT_TRUE(cli.Connect(url).IsOK());

    for (int i = 0; i < 100 && srv.GetSessionCount() == 0; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    auto ids = srv.GetSessionIds();
    EXPECT_EQ(ids.size(), 1u);
    EXPECT_FALSE(srv.GetRemoteIp(ids[0]).empty());

    cli.Disconnect();
    srv.Stop();
}
