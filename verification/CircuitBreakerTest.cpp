#include <gtest/gtest.h>
#include "CoreKit/Utils/CircuitBreaker.h"
#include "CoreKit/Utils/Result.h"

using namespace CoreKit;

// ── 기본 상태 전환 ─────────────────────────────────────────────────────────

TEST(CircuitBreakerTest, InitiallyClosed)
{
    CircuitBreaker cb;
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Closed);
    EXPECT_EQ(cb.GetFailureCount(), 0);
}

TEST(CircuitBreakerTest, SuccessfulCallsKeepClosed)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(3);

    for (int i = 0; i < 10; ++i)
    {
        auto r = cb.Call<Result<int>>([]() { return Result<int>(42); });
        EXPECT_TRUE(r.IsOK());
        EXPECT_EQ(r.Value(), 42);
    }
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Closed);
}

TEST(CircuitBreakerTest, OpenAfterFailureThreshold)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(3);

    for (int i = 0; i < 3; ++i)
        cb.Call<Result<int>>([]() { return Result<int>("error"); });

    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Open);
}

TEST(CircuitBreakerTest, OpenRejectsCallsImmediately)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(1);

    cb.Call<Result<int>>([]() { return Result<int>("fail"); });
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Open);

    auto r = cb.Call<Result<int>>([]() { return Result<int>(99); });
    EXPECT_TRUE(r.IsError());
    EXPECT_NE(r.Error().find("Open"), std::string::npos);
}

TEST(CircuitBreakerTest, HalfOpenAfterTimeout)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(1);
    cb.SetResetTimeout(50);  // 50ms

    cb.Call<Result<int>>([]() { return Result<int>("fail"); });
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Open);

    std::this_thread::sleep_for(std::chrono::milliseconds(60));

    // 다음 호출 시 HalfOpen으로 전환 후 실행
    auto r = cb.Call<Result<int>>([]() { return Result<int>(1); });
    EXPECT_TRUE(r.IsOK());
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Closed);
}

TEST(CircuitBreakerTest, HalfOpenFailureReopensCircuit)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(1);
    cb.SetResetTimeout(50);

    cb.Call<Result<int>>([]() { return Result<int>("fail"); });
    std::this_thread::sleep_for(std::chrono::milliseconds(60));

    // HalfOpen 상태에서 실패 → Open으로 복귀
    cb.Call<Result<int>>([]() { return Result<int>("fail again"); });
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Open);
}

TEST(CircuitBreakerTest, SuccessThresholdClosesFromHalfOpen)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(1);
    cb.SetResetTimeout(50);
    cb.SetSuccessThreshold(2);

    cb.Call<Result<int>>([]() { return Result<int>("fail"); });
    std::this_thread::sleep_for(std::chrono::milliseconds(60));

    // 1번 성공: HalfOpen 유지 (successThreshold=2)
    cb.Call<Result<int>>([]() { return Result<int>(1); });
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::HalfOpen);

    // 2번 성공: Closed 전환
    cb.Call<Result<int>>([]() { return Result<int>(2); });
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Closed);
}

TEST(CircuitBreakerTest, ManualReset)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(1);
    cb.Call<Result<int>>([]() { return Result<int>("fail"); });
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Open);

    cb.Reset();
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Closed);
    EXPECT_EQ(cb.GetFailureCount(), 0);
}

// ── 예외 처리 (catch-all) ──────────────────────────────────────────────────

TEST(CircuitBreakerTest, ExceptionCountsAsFailure)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(1);

    auto r = cb.Call<Result<int>>([]() -> Result<int> {
        throw std::runtime_error("oops");
    });

    EXPECT_TRUE(r.IsError());
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Open);
}

TEST(CircuitBreakerTest, NonStdExceptionCountsAsFailure)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(1);

    auto r = cb.Call<Result<std::string>>([]() -> Result<std::string> {
        throw 42;  // 비표준 예외
    });

    EXPECT_TRUE(r.IsError());
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Open);
}

// ── 동시성 ─────────────────────────────────────────────────────────────────

TEST(CircuitBreakerTest, ConcurrentCallsAreSafe)
{
    CircuitBreaker cb;
    cb.SetFailureThreshold(100);

    std::vector<std::thread> threads;
    std::atomic<int> successCount{0};

    for (int i = 0; i < 20; ++i)
    {
        threads.emplace_back([&cb, &successCount]() {
            for (int j = 0; j < 50; ++j)
            {
                auto r = cb.Call<Result<int>>([]() { return Result<int>(1); });
                if (r.IsOK()) successCount.fetch_add(1);
            }
        });
    }
    for (auto& t : threads) t.join();

    EXPECT_EQ(successCount.load(), 1000);
    EXPECT_EQ(cb.GetState(), CircuitBreaker::State::Closed);
}
