#pragma once
#include "../CoreKitTypes.h"
#include <chrono>
#include <mutex>
#include <condition_variable>

namespace CoreKit
{
    /**
     * @brief 토큰 버킷 알고리즘 기반 Rate Limiter.
     *
     * 지정한 윈도우 시간 동안 최대 N번의 요청을 허용합니다.
     * TryAcquire()는 비차단(non-blocking), Acquire()는 차단(blocking)입니다.
     *
     * @code
     * RateLimiter limiter;
     * limiter.SetRate(100, std::chrono::seconds(1));  // 초당 100회
     *
     * // 비차단
     * if (!limiter.TryAcquire()) return Result<void>(ErrorCode::RateLimited, "Too many requests");
     *
     * // 차단 (공간이 생길 때까지 대기)
     * limiter.Acquire();
     * @endcode
     */
    class COREKIT_API RateLimiter
    {
    public:
        RateLimiter();

        /**
         * @brief 허용 속도를 설정합니다.
         * @param count  windowDuration 동안 허용할 최대 토큰 수
         * @param window 시간 윈도우 (기본: 1초)
         */
        void SetRate(size_t count,
                     std::chrono::milliseconds window = std::chrono::seconds(1));

        /**
         * @brief 토큰 1개를 즉시 획득합니다.
         * @return 토큰을 얻으면 true, 한도 초과면 false
         */
        bool TryAcquire(size_t tokens = 1);

        /**
         * @brief 토큰 1개를 획득할 때까지 대기합니다.
         * @param timeout 최대 대기 시간. std::chrono::milliseconds::zero() 이면 무한 대기.
         * @return 타임아웃 전에 토큰을 얻으면 true
         */
        bool Acquire(size_t tokens = 1,
                     std::chrono::milliseconds timeout = std::chrono::milliseconds::zero());

        /// @brief 현재 사용 가능한 토큰 수를 반환합니다.
        size_t Available() const;

        /// @brief 카운터를 초기 상태(maxTokens)로 리셋합니다.
        void   Reset();

    private:
        void Refill() const;   // 시간 경과에 따른 토큰 보충 (잠금 내부에서 호출)

        mutable std::mutex              m_mutex;
        mutable std::condition_variable m_cv;
        mutable size_t                  m_tokens        = 0;
        size_t                          m_maxTokens     = 100;
        std::chrono::milliseconds       m_window        { 1000 };
        mutable std::chrono::steady_clock::time_point m_lastRefill;
    };
}
