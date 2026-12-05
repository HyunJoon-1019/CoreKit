#include <gtest/gtest.h>
#include <thread>
#include <atomic>
#include "CoreKit/Network/UDP/UDPServer.h"
#include "CoreKit/Network/UDP/UDPClient.h"

using namespace CoreKit;

TEST(UDPTest, ServerClientSendReceive) {
    UDPServer server;
    UDPClient client;

    ASSERT_TRUE(server.Init().IsOK());
    ASSERT_TRUE(client.Init().IsOK());

    auto received = std::make_shared<std::atomic<bool>>(false);
    UDPServerRecvCallback cb = [received](const uint8_t* data, size_t size, const std::string& ip, int port) {
        std::string msg(reinterpret_cast<const char*>(data), size);
        if (msg == "UDP_TEST_MSG") {
            *received = true;
        }
    };
    server.SetOnReceived(cb);

    ASSERT_TRUE(server.Bind(9091).IsOK());

    std::string testMsg = "UDP_TEST_MSG";
    std::vector<uint8_t> payload(testMsg.begin(), testMsg.end());
    client.SendTo("127.0.0.1", 9091, payload.data(), payload.size());

    std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Wait for message to arrive

    EXPECT_TRUE(received->load());

    server.Shutdown();
    client.Shutdown();
}
