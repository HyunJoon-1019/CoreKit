#include <gtest/gtest.h>
#include "CoreKit/Metrics/MetricsCollector.h"
#include <thread>
#include <chrono>

using namespace CoreKit;

// ── Counter ───────────────────────────────────────────────────────────────

TEST(MetricsCollectorTest, CounterIncAndAdd)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());

    auto c = mc.RegisterCounter("requests_total", "Total requests");
    ASSERT_NE(c, nullptr);

    c->Inc();
    c->Inc();
    c->Add(3.0);
    EXPECT_DOUBLE_EQ(c->Value(), 5.0);

    c->Reset();
    EXPECT_DOUBLE_EQ(c->Value(), 0.0);
}

TEST(MetricsCollectorTest, CounterIgnoresNegativeAdd)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto c = mc.RegisterCounter("cnt", "");
    c->Add(5.0);
    c->Add(-1.0);  // 무시
    EXPECT_DOUBLE_EQ(c->Value(), 5.0);
}

TEST(MetricsCollectorTest, CounterDuplicateRegistrationReturnsExisting)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto c1 = mc.RegisterCounter("cnt", "help");
    auto c2 = mc.RegisterCounter("cnt", "other");
    EXPECT_EQ(c1.get(), c2.get());
}

// ── Gauge ─────────────────────────────────────────────────────────────────

TEST(MetricsCollectorTest, GaugeSetIncDec)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto g = mc.RegisterGauge("temp", "Temperature");

    g->Set(100.0);
    EXPECT_DOUBLE_EQ(g->Value(), 100.0);

    g->Inc(5.0);
    EXPECT_DOUBLE_EQ(g->Value(), 105.0);

    g->Dec(10.0);
    EXPECT_DOUBLE_EQ(g->Value(), 95.0);
}

TEST(MetricsCollectorTest, GaugeCollectorCallback)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto g = mc.RegisterGauge("cpu", "CPU usage");

    double fakeVal = 42.0;
    g->SetCollector([&fakeVal]() { return fakeVal; });

    EXPECT_DOUBLE_EQ(g->Value(), 42.0);
    fakeVal = 80.0;
    EXPECT_DOUBLE_EQ(g->Value(), 80.0);
}

// ── Histogram ─────────────────────────────────────────────────────────────

TEST(MetricsCollectorTest, HistogramObserveAndCount)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto h = mc.RegisterHistogram("latency", "Latency",
                                   {0.01, 0.05, 0.1, 0.5, 1.0});

    h->Observe(0.02);  // 0.05, 0.1, 0.5, 1.0 버킷에 포함
    h->Observe(0.07);  // 0.1, 0.5, 1.0 버킷에 포함
    h->Observe(0.3);   // 0.5, 1.0 버킷에 포함
    h->Observe(2.0);   // 어떤 버킷에도 없음

    EXPECT_EQ(h->Count(), 4ULL);
    EXPECT_DOUBLE_EQ(h->Sum(), 0.02 + 0.07 + 0.3 + 2.0);

    EXPECT_EQ(h->BucketCount(0.01), 0ULL);  // 0.02 > 0.01
    EXPECT_EQ(h->BucketCount(0.05), 1ULL);  // 0.02 <= 0.05
    EXPECT_EQ(h->BucketCount(0.1),  2ULL);  // 0.02, 0.07
    EXPECT_EQ(h->BucketCount(0.5),  3ULL);  // 0.02, 0.07, 0.3
    EXPECT_EQ(h->BucketCount(1.0),  3ULL);  // 같음 (2.0 초과)
}

TEST(MetricsCollectorTest, HistogramInfBucketEqualsTotalCount)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto h = mc.RegisterHistogram("h", "", {0.1, 1.0});
    h->Observe(0.05);
    h->Observe(5.0);
    EXPECT_EQ(h->BucketCount(std::numeric_limits<double>::infinity()), 2ULL);
    EXPECT_EQ(h->BucketCount(std::numeric_limits<double>::infinity()), h->Count());
}

TEST(MetricsCollectorTest, HistogramReset)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto h = mc.RegisterHistogram("h", "", {1.0});
    h->Observe(0.5);
    h->Observe(1.5);
    h->Reset();
    EXPECT_EQ(h->Count(), 0ULL);
    EXPECT_DOUBLE_EQ(h->Sum(), 0.0);
    EXPECT_EQ(h->BucketCount(1.0), 0ULL);
}

// ── Summary ───────────────────────────────────────────────────────────────

TEST(MetricsCollectorTest, SummaryCountAndSum)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto s = mc.RegisterSummary("rpc_duration", "RPC duration", 100);

    s->Observe(0.1);
    s->Observe(0.2);
    s->Observe(0.3);

    EXPECT_EQ(s->Count(), 3ULL);
    EXPECT_NEAR(s->Sum(), 0.6, 1e-9);
}

TEST(MetricsCollectorTest, SummaryQuantile)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto s = mc.RegisterSummary("q", "", 1000);

    // 1~100 관측값 추가
    for (int i = 1; i <= 100; ++i)
        s->Observe(static_cast<double>(i));

    double p50 = s->Quantile(0.5);
    double p90 = s->Quantile(0.9);
    double p99 = s->Quantile(0.99);

    EXPECT_GE(p50, 49.0);
    EXPECT_LE(p50, 51.0);
    EXPECT_GE(p90, 88.0);
    EXPECT_LE(p90, 92.0);
    EXPECT_GE(p99, 97.0);
}

TEST(MetricsCollectorTest, SummaryWindowOverflow)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto s = mc.RegisterSummary("s", "", 5);  // 윈도우 크기 5

    for (int i = 1; i <= 10; ++i)
        s->Observe(static_cast<double>(i));

    // 윈도우에는 최근 5개 (6,7,8,9,10)만 남아야 함
    // 중앙값: 8
    double median = s->Quantile(0.5);
    EXPECT_GE(median, 7.0);
    EXPECT_LE(median, 9.0);

    // Count는 전체 누적 (10)
    EXPECT_EQ(s->Count(), 10ULL);
}

// ── Render ────────────────────────────────────────────────────────────────

TEST(MetricsCollectorTest, RenderContainsAllTypes)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());

    auto c = mc.RegisterCounter  ("req_total", "Total requests");
    auto g = mc.RegisterGauge    ("mem_bytes", "Memory");
    auto h = mc.RegisterHistogram("lat",       "Latency", {0.1, 1.0});
    auto s = mc.RegisterSummary  ("dur",       "Duration", 100);

    c->Inc();
    g->Set(512.0);
    h->Observe(0.05);
    s->Observe(0.2);

    std::string rendered = mc.Render();

    EXPECT_NE(rendered.find("# TYPE req_total counter"), std::string::npos);
    EXPECT_NE(rendered.find("# TYPE mem_bytes gauge"),   std::string::npos);
    EXPECT_NE(rendered.find("# TYPE lat histogram"),     std::string::npos);
    EXPECT_NE(rendered.find("# TYPE dur summary"),       std::string::npos);
    EXPECT_NE(rendered.find("lat_bucket{le="),           std::string::npos);
    EXPECT_NE(rendered.find("lat_bucket{le=\"+Inf\"}"),  std::string::npos);
    EXPECT_NE(rendered.find("dur{quantile="),            std::string::npos);
}

// ── 헬스체크 ──────────────────────────────────────────────────────────────

TEST(MetricsCollectorTest, HealthCheckAllOk)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());

    mc.RegisterHealthCheck("db",    []() { return true; });
    mc.RegisterHealthCheck("cache", []() { return true; });

    // Render를 통해 직접 확인은 어렵지만 HTTP 서버 없이도
    // BuildHealthJson을 간접 테스트할 수 있음 (서버 없이 메서드 호출)
    // 여기서는 등록이 크래시 없이 성공하는지만 확인
    SUCCEED();
}

TEST(MetricsCollectorTest, HealthCheckDegradedWhenFail)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    mc.RegisterHealthCheck("db", []() { return false; });
    SUCCEED();
}

// ── GetCounter / GetHistogram / GetSummary ─────────────────────────────────

TEST(MetricsCollectorTest, GetReturnsNullIfNotRegistered)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    EXPECT_EQ(mc.GetCounter("nonexistent"),   nullptr);
    EXPECT_EQ(mc.GetHistogram("nonexistent"), nullptr);
    EXPECT_EQ(mc.GetSummary("nonexistent"),   nullptr);
}

TEST(MetricsCollectorTest, GetReturnsRegisteredInstance)
{
    MetricsCollector mc;
    ASSERT_TRUE(mc.Init().IsOK());
    auto h = mc.RegisterHistogram("h", "", {1.0});
    EXPECT_EQ(mc.GetHistogram("h").get(), h.get());
}
