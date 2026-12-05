#include <gtest/gtest.h>
#include "CoreKit/Network/TCP/TCPServer.h"
#include "CoreKit/Network/TCP/TCPClient.h"
#include <atomic>
#include <thread>
#include <chrono>

using namespace CoreKit;

class NetworkTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(NetworkTest, TCPSplitConnectDisconnectStress) {
    TCPServer server;
    EXPECT_TRUE(server.Init().IsOK());

    auto acceptCount = std::make_shared<std::atomic<int>>(0);
    auto disconnectCount = std::make_shared<std::atomic<int>>(0);

    server.SetOnConnected([acceptCount](std::shared_ptr<TCPSession>) {
        (*acceptCount)++;
    });
    server.SetOnDisconnected([disconnectCount](std::shared_ptr<TCPSession>) {
        (*disconnectCount)++;
    });

    int testPort = 30005;
    EXPECT_TRUE(server.Listen(testPort, 128).IsOK());

    const int NUM_CLIENTS = 10;
    std::vector<std::unique_ptr<TCPClient>> clients;

    // Connect sequentially
    for (int i = 0; i < NUM_CLIENTS; ++i) {
        auto client = std::make_unique<TCPClient>();
        EXPECT_TRUE(client->Init().IsOK());
        
        client->SetMode(SocketMode::Async);
        EXPECT_TRUE(client->Connect("127.0.0.1", testPort).IsOK());
        
        clients.push_back(std::move(client));
    }

    // Wait for connection acceptances (up to 10s to handle build machine load)
    auto start = std::chrono::steady_clock::now();
    while (acceptCount->load() < NUM_CLIENTS && 
           std::chrono::steady_clock::now() - start < std::chrono::seconds(10)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    EXPECT_EQ(acceptCount->load(), NUM_CLIENTS);

    for (auto& client : clients) {
        client->Disconnect();
        client->Shutdown();
    }
    clients.clear();

    start = std::chrono::steady_clock::now();
    while (disconnectCount->load() < NUM_CLIENTS && 
           std::chrono::steady_clock::now() - start < std::chrono::seconds(10)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    EXPECT_EQ(disconnectCount->load(), NUM_CLIENTS);
    
    server.Stop();
    server.Shutdown();
}

TEST_F(NetworkTest, TLSHandshakeFailureNegativeTest) {
    TCPServer server;
    EXPECT_TRUE(server.Init().IsOK());

    int testPort = 30006;
    server.SetSecurityMode(SecurityMode::TLS);
    // Ignore SetCertificate so missing cert should cause handshake failure
    EXPECT_TRUE(server.Listen(testPort, 128).IsOK());

    TCPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetSecurityMode(SecurityMode::TLS);

    // Some implementations connect successfully at socket level, but TLS handshake fails.
    // Error could be returned either locally at connect time or later via IsConnected().
    auto res = client.Connect("127.0.0.1", testPort);
    
    if (res.IsOK()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        EXPECT_FALSE(client.IsConnected());
    } else {
        EXPECT_FALSE(res.IsOK());
    }

    client.Shutdown();
    server.Stop();
    server.Shutdown();
}
