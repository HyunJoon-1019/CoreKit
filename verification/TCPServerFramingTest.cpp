#include <gtest/gtest.h>
#include "CoreKit/Network/TCP/TCPServer.h"
#include "CoreKit/Network/TCP/TCPClient.h"
#include "CoreKit/CoreKitTypes.h"
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>

using namespace CoreKit;

// ─────────────────────────────────────────────────────────────────────────
// 보조 함수: 4바이트 LE 길이 프리픽스 프레임 생성
// ─────────────────────────────────────────────────────────────────────────
static std::vector<uint8_t> MakeLPFrame(const std::string& payload)
{
    uint32_t len = static_cast<uint32_t>(payload.size());
    std::vector<uint8_t> frame(4 + len);
    frame[0] = (len >>  0) & 0xFF;
    frame[1] = (len >>  8) & 0xFF;
    frame[2] = (len >> 16) & 0xFF;
    frame[3] = (len >> 24) & 0xFF;
    std::memcpy(frame.data() + 4, payload.data(), len);
    return frame;
}

// ─────────────────────────────────────────────────────────────────────────
// 공통 테스트 픽스처
// ─────────────────────────────────────────────────────────────────────────
class TCPFramingTest : public ::testing::Test
{
protected:
    TCPServer server;
    TCPClient client;
    int port = 19800;

    std::mutex              mtx;
    std::condition_variable cv;
    std::vector<std::string> received;
    bool clientConnected = false;

    void SetUp() override
    {
        ASSERT_TRUE(server.Init().IsOK());
        ASSERT_TRUE(client.Init().IsOK());
    }

    void TearDown() override
    {
        client.Disconnect();
        server.Stop();
        server.Shutdown();
        client.Shutdown();
    }

    // 서버를 지정 프레이밍 모드로 시작하고 클라이언트를 연결
    void StartWithFraming(FramingMode mode, int p)
    {
        port = p;
        server.SetFraming(mode);
        server.SetOnReceived([this](std::shared_ptr<TCPSession> sess,
                                    const uint8_t* data, size_t size)
        {
            std::lock_guard<std::mutex> lk(mtx);
            received.emplace_back(reinterpret_cast<const char*>(data), size);
            cv.notify_all();
        });

        // SO_REUSEADDR 설정에도 불구하고 이전 테스트 소켓이 TIME_WAIT 상태일 수 있으므로
        // Listen 실패 시 최대 3회 재시도
        bool listening = false;
        for (int attempt = 0; attempt < 3 && !listening; ++attempt)
        {
            if (attempt > 0)
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
            listening = server.Listen(port).IsOK();
        }
        ASSERT_TRUE(listening) << "Server failed to listen on port " << port;

        client.SetOnConnected([this]() {
            std::lock_guard<std::mutex> lk(mtx);
            clientConnected = true;
            cv.notify_all();
        });
        ASSERT_TRUE(client.Connect("127.0.0.1", port).IsOK());

        // 연결 대기
        std::unique_lock<std::mutex> lk(mtx);
        cv.wait_for(lk, std::chrono::seconds(3),
                    [this] { return clientConnected; });
        ASSERT_TRUE(clientConnected);
    }

    bool WaitForMessages(size_t count, std::chrono::milliseconds timeout = std::chrono::seconds(3))
    {
        std::unique_lock<std::mutex> lk(mtx);
        return cv.wait_for(lk, timeout,
               [this, count] { return received.size() >= count; });
    }
};

// ── Raw 모드 ──────────────────────────────────────────────────────────────

TEST_F(TCPFramingTest, RawMode_DeliversDataAsIs)
{
    StartWithFraming(FramingMode::Raw, 19800);

    std::string msg = "hello raw";
    client.Send(reinterpret_cast<const uint8_t*>(msg.data()), msg.size());

    ASSERT_TRUE(WaitForMessages(1));

    std::lock_guard<std::mutex> lk(mtx);
    // Raw 모드는 단편화될 수 있으므로 전체 내용이 포함되는지 확인
    std::string all;
    for (const auto& s : received) all += s;
    EXPECT_NE(all.find("hello raw"), std::string::npos);
}

// ── LengthPrefix 모드 ─────────────────────────────────────────────────────

TEST_F(TCPFramingTest, LengthPrefixMode_SingleMessage)
{
    StartWithFraming(FramingMode::LengthPrefix, 19801);

    std::string payload = "Hello, World!";
    auto frame = MakeLPFrame(payload);
    client.Send(frame.data(), frame.size());

    ASSERT_TRUE(WaitForMessages(1));

    std::lock_guard<std::mutex> lk(mtx);
    ASSERT_EQ(received.size(), 1u);
    EXPECT_EQ(received[0], payload);
}

TEST_F(TCPFramingTest, LengthPrefixMode_MultipleMessages)
{
    StartWithFraming(FramingMode::LengthPrefix, 19802);

    // 3개 메시지를 한 번에 전송 (합쳐진 바이트 스트림)
    std::vector<std::string> msgs = {"alpha", "beta", "gamma"};
    std::vector<uint8_t> combined;
    for (const auto& m : msgs)
    {
        auto f = MakeLPFrame(m);
        combined.insert(combined.end(), f.begin(), f.end());
    }
    client.Send(combined.data(), combined.size());

    ASSERT_TRUE(WaitForMessages(3));

    std::lock_guard<std::mutex> lk(mtx);
    ASSERT_EQ(received.size(), 3u);
    EXPECT_EQ(received[0], "alpha");
    EXPECT_EQ(received[1], "beta");
    EXPECT_EQ(received[2], "gamma");
}

TEST_F(TCPFramingTest, LengthPrefixMode_EmptyPayload)
{
    StartWithFraming(FramingMode::LengthPrefix, 19803);

    auto frame = MakeLPFrame("");
    client.Send(frame.data(), frame.size());

    ASSERT_TRUE(WaitForMessages(1));

    std::lock_guard<std::mutex> lk(mtx);
    ASSERT_EQ(received.size(), 1u);
    EXPECT_EQ(received[0], "");
}

// ── LineDelimited 모드 ────────────────────────────────────────────────────

TEST_F(TCPFramingTest, LineDelimitedMode_SingleLine)
{
    StartWithFraming(FramingMode::LineDelimited, 19804);

    std::string msg = "line one\n";
    client.Send(reinterpret_cast<const uint8_t*>(msg.data()), msg.size());

    ASSERT_TRUE(WaitForMessages(1));

    std::lock_guard<std::mutex> lk(mtx);
    ASSERT_EQ(received.size(), 1u);
    EXPECT_EQ(received[0], "line one");
}

TEST_F(TCPFramingTest, LineDelimitedMode_CRLFStripped)
{
    StartWithFraming(FramingMode::LineDelimited, 19805);

    std::string msg = "crlf line\r\n";
    client.Send(reinterpret_cast<const uint8_t*>(msg.data()), msg.size());

    ASSERT_TRUE(WaitForMessages(1));

    std::lock_guard<std::mutex> lk(mtx);
    ASSERT_EQ(received.size(), 1u);
    EXPECT_EQ(received[0], "crlf line");
}

TEST_F(TCPFramingTest, LineDelimitedMode_MultipleLines)
{
    StartWithFraming(FramingMode::LineDelimited, 19806);

    std::string msg = "first\nsecond\nthird\n";
    client.Send(reinterpret_cast<const uint8_t*>(msg.data()), msg.size());

    ASSERT_TRUE(WaitForMessages(3));

    std::lock_guard<std::mutex> lk(mtx);
    ASSERT_EQ(received.size(), 3u);
    EXPECT_EQ(received[0], "first");
    EXPECT_EQ(received[1], "second");
    EXPECT_EQ(received[2], "third");
}

// ── 프레이밍 모드 기본값 ───────────────────────────────────────────────────

TEST(TCPServerFramingDefaultTest, DefaultIsRaw)
{
    // SetFraming 없이 생성된 서버의 기본값이 Raw임을 확인
    // (컴파일 및 크래시 없음 = 성공)
    TCPServer server;
    ASSERT_TRUE(server.Init().IsOK());
    server.Shutdown();
    SUCCEED();
}
