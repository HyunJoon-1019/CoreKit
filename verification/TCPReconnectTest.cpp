#include <gtest/gtest.h>
#include "CoreKit/Network/TCP/TCPClient.h"
#include "CoreKit/Network/TCP/TCPServer.h"
#include <thread>
#include <chrono>
#include <atomic>
#include <string>
#include <cstring>
#include <vector>

using namespace CoreKit;

// ── AutoReconnect 설정 API 테스트 ─────────────────────────────────────────

TEST(TCPReconnectTest, SetAutoReconnect_DoesNotCrash) {
    TCPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetAutoReconnect(true, 3, 500);
    client.SetAutoReconnect(false);
    client.Shutdown();
}

// ── FramingMode 설정 API 테스트 ───────────────────────────────────────────

TEST(TCPReconnectTest, SetFraming_DoesNotCrash) {
    TCPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetFraming(FramingMode::Raw);
    client.SetFraming(FramingMode::LengthPrefix);
    client.SetFraming(FramingMode::LineDelimited);
    client.Shutdown();
}

// ── 자동 재연결 실제 동작 테스트 (네트워크 필요) ─────────────────────────────

TEST(TCPReconnectTest, AutoReconnect_ReconnectsAfterServerRestart) {
    const std::string ip   = "127.0.0.1";
    const int         port = 19876;

    // 1. 서버 시작
    auto server = std::make_shared<TCPServer>();
    EXPECT_TRUE(server->Init().IsOK());
    EXPECT_TRUE(server->Listen(port, 128).IsOK());

    // 2. 클라이언트 연결
    TCPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetAutoReconnect(true, 10, 200);  // 최대 10회, 200ms 간격

    std::atomic<int>  connectCount{0};
    std::atomic<bool> disconnected{false};

    client.SetOnConnected   ([&]() { ++connectCount; });
    client.SetOnDisconnected([&]() { disconnected = true; });

    EXPECT_TRUE(client.Connect(ip, port).IsOK());

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (connectCount.load() < 1 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_GE(connectCount.load(), 1);

    // 3. 서버 재시작 (연결 끊기 유발)
    server->Shutdown();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!disconnected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(disconnected);

    // 4. 서버 재시작
    server = std::make_shared<TCPServer>();
    EXPECT_TRUE(server->Init().IsOK());
    EXPECT_TRUE(server->Listen(port, 128).IsOK());

    // 5. 자동 재연결 대기 (초기 200ms + 지터, 최대 30초 허용)
    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
    while (connectCount.load() < 2 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_GE(connectCount.load(), 2);

    client.SetAutoReconnect(false);
    client.Shutdown();
    server->Shutdown();
}

// ── LengthPrefix 프레이밍 통합 테스트 ────────────────────────────────────

TEST(TCPReconnectTest, Framing_LengthPrefix_RoundTrip) {
    const std::string ip   = "127.0.0.1";
    const int         port = 19877;

    auto server = std::make_shared<TCPServer>();
    EXPECT_TRUE(server->Init().IsOK());

    std::atomic<bool> msgReceived{false};
    std::string receivedStr;

    server->SetOnReceived([&](std::shared_ptr<TCPSession> session,
                               const uint8_t* d, size_t n) {
        receivedStr.assign(reinterpret_cast<const char*>(d), n);
        msgReceived = true;
    });
    server->SetFraming(FramingMode::LengthPrefix); // 클라이언트와 동일한 프레임 모드
    EXPECT_TRUE(server->Listen(port, 128).IsOK());

    TCPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetFraming(FramingMode::LengthPrefix);
    EXPECT_TRUE(client.Connect(ip, port).IsOK());

    // 4바이트 길이 프리픽스 + 페이로드 수동 조립
    std::string payload = "framed message";
    uint32_t len = static_cast<uint32_t>(payload.size());
    std::vector<uint8_t> frame(4 + len);
    std::memcpy(frame.data(), &len, 4);
    std::memcpy(frame.data() + 4, payload.data(), len);
    EXPECT_TRUE(client.Send(frame.data(), frame.size()).IsOK());

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!msgReceived && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

    EXPECT_TRUE(msgReceived);
    EXPECT_EQ(receivedStr, payload);

    client.Shutdown();
    server->Shutdown();
}
