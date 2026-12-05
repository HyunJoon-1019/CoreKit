#include <gtest/gtest.h>
#include "CoreKit/Network/WSClient.h"
#include <thread>
#include <chrono>

using namespace CoreKit;

// ─────────────────────────────────────────────────────────────────────────
// 참고: WSClient는 실제 네트워크 연결이 필요하므로 단위 테스트 대부분은
//       "초기화·설정 API" 및 "연결 안 된 상태에서의 에러 처리"를 검증합니다.
//       실제 서버와의 통합 테스트는 TEST_CATEGORY "integration" 로 분리하세요.
// ─────────────────────────────────────────────────────────────────────────

// ── 생명주기 ──────────────────────────────────────────────────────────────

TEST(WSClientTest, InitAndShutdown)
{
    WSClient ws;
    EXPECT_TRUE(ws.Init().IsOK());
    EXPECT_FALSE(ws.IsConnected());
    ws.Shutdown();
}

TEST(WSClientTest, DoubleInitIsOK)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    EXPECT_TRUE(ws.Init().IsOK());  // 중복 Init은 이미 초기화된 인스턴스를 반환
}

TEST(WSClientTest, ShutdownWithoutInitIsOK)
{
    WSClient ws;
    ws.Shutdown();  // 초기화 없이 호출해도 크래시 없음
    SUCCEED();
}

// ── 설정 API ──────────────────────────────────────────────────────────────

TEST(WSClientTest, SetOptions_NoCrash)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());

    ws.SetVerifyCertificate(false);
    ws.SetConnectTimeout(5000);
    ws.SetExtraHeader("Authorization", "Bearer token");
    ws.SetAutoReconnect(true, 3, 500);
    SUCCEED();
}

TEST(WSClientTest, SetCallbacks_NoCrash)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());

    ws.SetOnConnected   ([]() {});
    ws.SetOnDisconnected([](int, const std::string&) {});
    ws.SetOnMessage     ([](bool, const uint8_t*, size_t) {});
    ws.SetOnError       ([](const std::string&) {});
    SUCCEED();
}

// ── 연결되지 않은 상태 에러 처리 ─────────────────────────────────────────

TEST(WSClientTest, SendText_WhenNotConnected_ReturnsError)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    auto r = ws.SendText("hello");
    EXPECT_FALSE(r.IsOK());
}

TEST(WSClientTest, SendBinary_WhenNotConnected_ReturnsError)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    const uint8_t data[] = {0x01, 0x02, 0x03};
    auto r = ws.SendBinary(data, sizeof(data));
    EXPECT_FALSE(r.IsOK());
}

TEST(WSClientTest, Ping_WhenNotConnected_ReturnsError)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    auto r = ws.Ping("test");
    EXPECT_FALSE(r.IsOK());
}

TEST(WSClientTest, Connect_InvalidUrl_ReturnsError)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    auto r = ws.Connect("not-a-valid-url");
    EXPECT_FALSE(r.IsOK());
}

TEST(WSClientTest, Connect_HttpUrlNotWs_ReturnsError)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    auto r = ws.Connect("http://example.com/");  // http:// 는 지원 안 함
    EXPECT_FALSE(r.IsOK());
}

TEST(WSClientTest, Connect_InvalidHost_ReturnsError)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    ws.SetConnectTimeout(1000);
    auto r = ws.Connect("ws://this.host.does.not.exist.local/");
    EXPECT_FALSE(r.IsOK());
}

// ── 미초기화 상태 에러 처리 ───────────────────────────────────────────────

TEST(WSClientTest, OperationsWithoutInit_ReturnError)
{
    WSClient ws;
    // Init() 없이 호출
    EXPECT_FALSE(ws.Connect("ws://localhost/").IsOK());
    EXPECT_FALSE(ws.SendText("hi").IsOK());
    EXPECT_FALSE(ws.Ping().IsOK());
    EXPECT_FALSE(ws.IsConnected());
}

// ── AutoReconnect 설정 동작 확인 ──────────────────────────────────────────

TEST(WSClientTest, AutoReconnect_CanBeEnabled)
{
    WSClient ws;
    ASSERT_TRUE(ws.Init().IsOK());
    // 설정만 해도 크래시가 없어야 함
    ws.SetAutoReconnect(true, 3, 200);
    ws.SetAutoReconnect(false, 0, 0);
    SUCCEED();
}

// ── 멀티 인스턴스 독립성 ──────────────────────────────────────────────────

TEST(WSClientTest, MultipleInstancesAreIndependent)
{
    WSClient ws1, ws2;
    ASSERT_TRUE(ws1.Init().IsOK());
    ASSERT_TRUE(ws2.Init().IsOK());

    ws1.SetVerifyCertificate(false);
    // ws2의 설정에 영향 없음 (크래시나 교차 오염 없음)
    EXPECT_FALSE(ws2.IsConnected());
    EXPECT_FALSE(ws1.IsConnected());
}
