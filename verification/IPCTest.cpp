#include <gtest/gtest.h>
#include "CoreKit/Network/IPC/IPCServer.h"
#include "CoreKit/Network/IPC/IPCClient.h"
#include <thread>
#include <chrono>
#include <atomic>
#include <string>
#include <vector>

using namespace CoreKit;

// ── 기본 초기화/종료 ──────────────────────────────────────────────────────

TEST(IPCTest, ServerInitShutdown) {
    IPCServer server;
    EXPECT_TRUE(server.Init().IsOK());
    server.Shutdown();
}

TEST(IPCTest, ClientInitShutdown) {
    IPCClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.Shutdown();
}

TEST(IPCTest, Server_DoubleInit) {
    IPCServer server;
    EXPECT_TRUE(server.Init().IsOK());
    EXPECT_TRUE(server.Init().IsOK());
    server.Shutdown();
}

TEST(IPCTest, Client_NotConnected) {
    IPCClient client;
    EXPECT_TRUE(client.Init().IsOK());
    EXPECT_FALSE(client.IsConnected());
    client.Shutdown();
}

// ── 실제 연결 테스트 ─────────────────────────────────────────────────────

TEST(IPCTest, ConnectAndSend) {
    const std::string pipeName = "corekit_ipc_test_01";

    IPCServer server;
    IPCClient client;
    EXPECT_TRUE(server.Init().IsOK());
    EXPECT_TRUE(client.Init().IsOK());

    std::atomic<bool> clientConnected{false};
    std::atomic<bool> serverReceived{false};
    std::string receivedMsg;

    server.SetOnClientConnected([&clientConnected]() {
        clientConnected = true;
    });
    server.SetOnReceived([&serverReceived, &receivedMsg](const uint8_t* d, size_t n) {
        receivedMsg.assign(reinterpret_cast<const char*>(d), n);
        serverReceived = true;
    });

    EXPECT_TRUE(server.Listen(pipeName).IsOK());
    EXPECT_TRUE(server.IsListening());

    // 잠시 후 클라이언트 연결
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(client.Connect(pipeName).IsOK());
    EXPECT_TRUE(client.IsConnected());

    // 연결 콜백 대기
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!clientConnected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_TRUE(clientConnected);

    // 클라이언트 → 서버 메시지 전송
    std::string msg = "hello from client";
    EXPECT_TRUE(client.Send(reinterpret_cast<const uint8_t*>(msg.data()), msg.size()).IsOK());

    // 수신 대기
    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!serverReceived && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

    EXPECT_TRUE(serverReceived);
    EXPECT_EQ(receivedMsg, msg);

    client.Shutdown();
    server.Shutdown();
}

TEST(IPCTest, ServerToClient_Send) {
    const std::string pipeName = "corekit_ipc_test_02";

    IPCServer server;
    IPCClient client;
    EXPECT_TRUE(server.Init().IsOK());
    EXPECT_TRUE(client.Init().IsOK());

    std::atomic<bool> serverConnected{false};
    std::atomic<bool> clientReceived{false};
    std::string receivedMsg;

    server.SetOnClientConnected([&serverConnected]() {
        serverConnected = true;
    });
    client.SetOnReceived([&clientReceived, &receivedMsg](const uint8_t* d, size_t n) {
        receivedMsg.assign(reinterpret_cast<const char*>(d), n);
        clientReceived = true;
    });

    EXPECT_TRUE(server.Listen(pipeName).IsOK());
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(client.Connect(pipeName).IsOK());

    // 연결 콜백 대기
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!serverConnected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_TRUE(serverConnected);

    // 서버 → 클라이언트 전송
    std::string msg = "hello from server";
    EXPECT_TRUE(server.Send(reinterpret_cast<const uint8_t*>(msg.data()), msg.size()).IsOK());

    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!clientReceived && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

    EXPECT_TRUE(clientReceived);
    EXPECT_EQ(receivedMsg, msg);

    client.Shutdown();
    server.Shutdown();
}

TEST(IPCTest, DisconnectCallback) {
    const std::string pipeName = "corekit_ipc_test_03";

    IPCServer server;
    IPCClient client;
    EXPECT_TRUE(server.Init().IsOK());
    EXPECT_TRUE(client.Init().IsOK());

    std::atomic<bool> clientConnected{false};
    std::atomic<bool> clientDisconnected{false};

    server.SetOnClientConnected   ([&]() { clientConnected    = true; });
    server.SetOnClientDisconnected([&]() { clientDisconnected = true; });

    EXPECT_TRUE(server.Listen(pipeName).IsOK());
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(client.Connect(pipeName).IsOK());

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!clientConnected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_TRUE(clientConnected);

    // 클라이언트 연결 해제 → 서버에 Disconnected 콜백 발화
    client.Disconnect();

    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!clientDisconnected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_TRUE(clientDisconnected);

    client.Shutdown();
    server.Shutdown();
}

TEST(IPCTest, LargePayload) {
    const std::string pipeName = "corekit_ipc_test_04";

    IPCServer server;
    IPCClient client;
    EXPECT_TRUE(server.Init().IsOK());
    EXPECT_TRUE(client.Init().IsOK());

    std::atomic<bool> serverConnected{false};
    std::atomic<bool> serverReceived{false};
    std::vector<uint8_t> receivedData;

    server.SetOnClientConnected([&]() { serverConnected = true; });
    server.SetOnReceived([&](const uint8_t* d, size_t n) {
        receivedData.assign(d, d + n);
        serverReceived = true;
    });

    EXPECT_TRUE(server.Listen(pipeName).IsOK());
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(client.Connect(pipeName).IsOK());

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!serverConnected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

    // 64KB 페이로드 전송
    std::vector<uint8_t> bigData(65536);
    for (size_t i = 0; i < bigData.size(); ++i) bigData[i] = static_cast<uint8_t>(i & 0xFF);
    EXPECT_TRUE(client.Send(bigData.data(), bigData.size()).IsOK());

    deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!serverReceived && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

    EXPECT_TRUE(serverReceived);
    EXPECT_EQ(receivedData, bigData);

    client.Shutdown();
    server.Shutdown();
}
