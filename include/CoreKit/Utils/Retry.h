#pragma once
#include "../CoreKitTypes.h"
#include <functional>
#include <thread>
#include <random>
#include <chrono>
#include <algorithm>

namespace CoreKit
{
    /**
     * @brief 지수 백오프(+ 선택적 지터) 기반 Retry 유틸리티.
     *
     * CircuitBreaker는 "차단"이 목적이고, Retry는 "재시도"가 목적입니다.
     * 두 가지를 조합해 사용하면 시스템 복원탄력성이 완성됩니다.
     *
     * @code
     * Retry retry;
     * retry.SetMaxAttempts(3);
     * retry.SetBaseDelay(100);      // 첫 재시도 100ms
     * retry.SetMaxDelay(5000);      // 최대 5초
     * retry.SetJitter(true);        // ±25% 무작위 지터
     *
     * auto result = retry.Execute<Result<HTTPResponse>>([&]() {
     *     return http.Get("https://api.example.com/data");
     * });
     * @endcode
     */
    class COREKIT_API Retry
    {
    public:
        Retry() = default;

        /// @brief 최대 시도 횟수 (초기 시도 포함). (기본: 3)
        void SetMaxAttempts(int n)        { m_maxAttempts = (n > 0) ? n : 1; }

        /// @brief 첫 번째 재시도 전 대기 시간 ms. (기본: 100)
        void SetBaseDelay (uint32_t ms)   { m_baseDelayMs  = ms; }

        /// @brief 지수 증가 시 최대 대기 시간 ms. (기본: 30,000)
        void SetMaxDelay  (uint32_t ms)   { m_maxDelayMs   = ms; }

        /// @brief 지터 활성화 시 ±25% 범위의 무작위 변동이 추가됩니다. (기본: false)
        void SetJitter    (bool enable)   { m_jitter       = enable; }

        /**
         * @brief 재시도 여부를 결정하는 조건 함수를 설정합니다.
         *
         * pred(errorMsg) == true  → 재시도 계속
         * pred(errorMsg) == false → 즉시 중단 (남은 시도 포기)
         *
         * 설정하지 않으면 모든 오류에 대해 재시도합니다 (기존 동작).
         *
         * @code
         * retry.SetRetryPredicate([](const std::string& err) {
         *     return err.find("timeout") != std::string::npos;  // timeout만 재시도
         * });
         * @endcode
         */
        void SetRetryPredicate(std::function<bool(const std::string& errorMsg)> pred)
        {
            m_retryPredicate = std::move(pred);
        }

        /**
         * @brief fn을 최대 maxAttempts회 실행합니다.
         *
         * - fn의 반환 타입은 Result<T> 이어야 합니다 (IsError() 를 가져야 함).
         * - 성공(IsOK())하거나 모든 시도가 소진되면 마지막 결과를 반환합니다.
         * - fn이 예외를 throw하면 실패로 카운트하고 오류 Result를 반환합니다.
         * - SetRetryPredicate()를 설정한 경우, predicate가 false를 반환하면 즉시 중단합니다.
         */
        template<typename R>
        R Execute(std::function<R()> fn)
        {
            R result;
            uint32_t delay = m_baseDelayMs;

            for (int attempt = 0; attempt < m_maxAttempts; ++attempt)
            {
                try { result = fn(); }
                catch (const std::exception& e)
                {
                    result = R(std::string("Exception: ") + e.what());
                }
                catch (...)
                {
                    result = R("Unknown exception in Retry::Execute");
                }

                if (result.IsOK()) return result;

                // Predicate: if the error is not retryable, stop immediately.
                if (m_retryPredicate && !m_retryPredicate(result.Error())) break;

                if (attempt + 1 == m_maxAttempts) break;

                uint32_t sleepMs = delay;
                if (m_jitter)
                {
                    // thread_local: seeded once per thread, not per call.
                    // Avoids repeated std::random_device syscalls and identical
                    // seeds on rapid successive retries.
                    static thread_local std::mt19937 rng(std::random_device{}());
                    // ±25% 지터
                    int range = static_cast<int>(delay / 4);
                    if (range > 0)
                    {
                        std::uniform_int_distribution<int> dist(-range, range);
                        int jitter = dist(rng);
                        sleepMs = static_cast<uint32_t>(
                            std::max(0, static_cast<int>(delay) + jitter));
                    }
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs));
                delay = std::min(delay * 2u, m_maxDelayMs);
            }

            return result;
        }

    private:
        int      m_maxAttempts = 3;
        uint32_t m_baseDelayMs = 100;
        uint32_t m_maxDelayMs  = 30000;
        bool     m_jitter      = false;
        std::function<bool(const std::string&)> m_retryPredicate;
    };
}
