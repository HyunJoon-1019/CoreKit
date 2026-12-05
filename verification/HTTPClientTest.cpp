#include <gtest/gtest.h>
#include "CoreKit/Network/HTTPClient.h"
#include <string>

using namespace CoreKit;

// ── 기본 초기화/종료 테스트 ────────────────────────────────────────────────

TEST(HTTPClientTest, InitShutdown) {
    HTTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.Shutdown();
}

TEST(HTTPClientTest, DoubleInit) {
    HTTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    // 중복 Init()은 OK를 반환해야 함
    EXPECT_TRUE(client.Init().IsOK());
    client.Shutdown();
}

TEST(HTTPClientTest, NotInitialized_Fails) {
    HTTPClient client;
    auto r = client.Get("http://example.com");
    // Init() 없이 호출하면 오류 반환
    EXPECT_TRUE(r.IsError());
}

// ── 설정 API 테스트 (크래시 없이 호출 가능한지 확인) ────────────────────────

TEST(HTTPClientTest, SettersDoNotCrash) {
    HTTPClient client;
    EXPECT_TRUE(client.Init().IsOK());

    client.SetTimeout(5000);
    client.SetConnectTimeout(3000);
    client.SetVerifyCertificate(false);
    client.SetUserAgent("TestAgent/1.0");
    client.SetDefaultHeader("X-Test", "value");
    client.SetFollowRedirects(false);
    client.SetMaxRedirects(3);

    client.Shutdown();
}

// ── 실제 HTTP 요청 테스트 (네트워크 사용 가능 환경에서만 통과) ───────────────
// 네트워크가 없는 CI 환경에서도 빌드는 통과해야 하므로 DISABLED_ 접두사 사용

TEST(HTTPClientTest, DISABLED_Get_HttpBin) {
    HTTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetVerifyCertificate(false);
    client.SetTimeout(10000);

    auto r = client.Get("http://httpbin.org/get");
    EXPECT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value().statusCode, 200);
    EXPECT_FALSE(r.Value().body.empty());

    client.Shutdown();
}

TEST(HTTPClientTest, DISABLED_Post_HttpBin) {
    HTTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetVerifyCertificate(false);
    client.SetTimeout(10000);
    client.SetDefaultHeader("Content-Type", "application/json");

    auto r = client.Post("http://httpbin.org/post", R"({"key":"value"})");
    EXPECT_TRUE(r.IsOK());
    EXPECT_EQ(r.Value().statusCode, 200);

    client.Shutdown();
}

TEST(HTTPClientTest, InvalidUrl_ReturnsError) {
    HTTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetTimeout(3000);
    client.SetConnectTimeout(2000);

    // 존재하지 않는 호스트 → 연결 실패 → IsError()
    auto r = client.Get("http://this-host-does-not-exist.invalid/path");
    EXPECT_TRUE(r.IsError());

    client.Shutdown();
}

// ── Keep-Alive: 동일 핸들로 연속 요청 ─────────────────────────────────────

TEST(HTTPClientTest, DISABLED_KeepAlive_MultipleRequests) {
    HTTPClient client;
    EXPECT_TRUE(client.Init().IsOK());
    client.SetVerifyCertificate(false);
    client.SetTimeout(10000);

    // 같은 핸들로 여러 번 요청해도 정상 동작해야 함
    for (int i = 0; i < 3; ++i)
    {
        auto r = client.Get("http://httpbin.org/get");
        EXPECT_TRUE(r.IsOK());
        EXPECT_EQ(r.Value().statusCode, 200);
    }

    client.Shutdown();
}
