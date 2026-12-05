#pragma once
#include "../CoreKitTypes.h"
#include <functional>
#include <mutex>
#include <chrono>
#include <atomic>

namespace CoreKit
{
    /**
     * @brief Circuit Breaker 패턴 구현.
     *
     * - Closed  : 정상 상태 — 요청을 통과시킵니다.
     * - Open    : 장애 상태 — 요청을 즉시 거부합니다. resetTimeout 이후 HalfOpen으로 전환.
     * - HalfOpen: 복구 시험 — 단 한 번의 요청을 허용하고 결과에 따라 Closed/Open으로 전환.
     *
     * @code
     * CircuitBreaker cb;
     * cb.SetFailureThreshold(5);
     * cb.SetResetTimeout(30000);
     * cb.SetOnStateChange([](auto from, auto to) {
     *     // from/to: CircuitBreaker::State
     * });
     *
     * auto result = cb.Call<Result<HTTPResponse>>([&]() {
     *     return http.Get("https://api.example.com/data");
     * });
     * @endcode
     */
    class COREKIT_API CircuitBreaker
    {
    public:
        enum class State { Closed, Open, HalfOpen };

        CircuitBreaker() = default;

        /// @brief N번 연속 실패 시 Open 상태로 전환합니다. (기본: 5)
        void SetFailureThreshold(int threshold);

        /// @brief Open 상태 유지 시간 ms. 이후 HalfOpen으로 전환됩니다. (기본: 30,000)
        void SetResetTimeout(uint32_t ms);

        /// @brief 성공 횟수가 이 값에 도달하면 HalfOpen → Closed 전환합니다. (기본: 1)
        void SetSuccessThreshold(int threshold);

        /**
         * @brief 상태 전환 시 호출될 콜백을 설정합니다.
         * @param cb (from, to) 순서로 이전/현재 상태가 전달됩니다.
         *           콜백은 m_mutex 밖에서 호출됩니다 — 내부에서 Call()을 재진입해도 안전합니다.
         */
        void SetOnStateChange(std::function<void(State from, State to)> cb)
        {
            std::lock_guard<std::mutex> lk(m_callbackMutex);
            m_onStateChangeCallback = std::move(cb);
        }

        /// @brief 현재 상태를 반환합니다.
        State GetState() const;

        /// @brief 누적 실패 횟수를 반환합니다.
        int GetFailureCount() const;

        /// @brief 수동으로 서킷을 닫습니다 (강제 복구).
        void Reset();

        /**
         * @brief 보호된 함수를 호출합니다.
         *
         * - Open 상태면 fn을 호출하지 않고 오류 Result를 반환합니다.
         * - fn의 반환 타입은 Result<T> 이어야 합니다.
         * - fn이 IsError()를 반환하면 실패로 카운트합니다.
         *
         * @tparam R  fn의 반환 타입 (Result<T>)
         */
        template<typename R>
        R Call(std::function<R()> fn)
        {
            // ── 사전 검사: Open → HalfOpen 전환 ─────────────────────────
            State prevState;
            State midState;
            {
                std::lock_guard<std::mutex> lk(m_mutex);
                prevState = m_state;
                if (m_state == State::Open)
                {
                    auto now = std::chrono::steady_clock::now();
                    if (std::chrono::duration_cast<std::chrono::milliseconds>(
                            now - m_openedAt).count() >= static_cast<long long>(m_resetTimeoutMs))
                    {
                        m_state = State::HalfOpen;
                        m_halfOpenSuccesses = 0;
                    }
                    else
                    {
                        return R("CircuitBreaker is Open — request rejected");
                    }
                }
                // Allow only one probe through at a time while HalfOpen.
                if (m_state == State::HalfOpen)
                {
                    if (m_halfOpenInProgress)
                        return R("CircuitBreaker is HalfOpen — probe already in flight");
                    m_halfOpenInProgress = true;
                }
                midState = m_state;
            }
            // Notify Open → HalfOpen (if it happened) outside the lock
            if (prevState != midState) FireStateChange(prevState, midState);

            // ── fn 실행 ───────────────────────────────────────────────────
            try
            {
                R result = fn();

                State postState;
                {
                    std::lock_guard<std::mutex> lk(m_mutex);
                    prevState = m_state;
                    if (result.IsError())
                    {
                        ++m_failureCount;
                        m_halfOpenSuccesses  = 0;
                        m_halfOpenInProgress = false;
                        if (m_failureCount >= m_failureThreshold || m_state == State::HalfOpen)
                        {
                            m_state    = State::Open;
                            m_openedAt = std::chrono::steady_clock::now();
                        }
                    }
                    else
                    {
                        ++m_halfOpenSuccesses;
                        if (m_state == State::HalfOpen && m_halfOpenSuccesses >= m_successThreshold)
                        {
                            m_state             = State::Closed;
                            m_failureCount      = 0;
                            m_halfOpenSuccesses = 0;
                            m_halfOpenInProgress = false;
                        }
                        else if (m_state == State::Closed)
                        {
                            m_failureCount       = 0;
                            m_halfOpenInProgress = false;
                        }
                        else
                        {
                            // HalfOpen, not yet at successThreshold — release the slot
                            m_halfOpenInProgress = false;
                        }
                    }
                    postState = m_state;
                }
                if (prevState != postState) FireStateChange(prevState, postState);
                return result;
            }
            catch (...)
            {
                State postState;
                {
                    std::lock_guard<std::mutex> lk(m_mutex);
                    prevState = m_state;
                    ++m_failureCount;
                    m_halfOpenSuccesses  = 0;
                    m_halfOpenInProgress = false;
                    if (m_failureCount >= m_failureThreshold || m_state == State::HalfOpen)
                    {
                        m_state    = State::Open;
                        m_openedAt = std::chrono::steady_clock::now();
                    }
                    postState = m_state;
                }
                if (prevState != postState) FireStateChange(prevState, postState);
                return R("CircuitBreaker: exception thrown by protected function");
            }
        }

    private:
        // Called outside m_mutex — safe for re-entrant Call() from the callback.
        void FireStateChange(State from, State to)
        {
            if (from == to) return;
            std::function<void(State, State)> cb;
            { std::lock_guard<std::mutex> lk(m_callbackMutex); cb = m_onStateChangeCallback; }
            if (cb) try { cb(from, to); } catch (...) {}
        }

        mutable std::mutex    m_mutex;
        mutable std::mutex    m_callbackMutex;
        std::function<void(State, State)> m_onStateChangeCallback;

        State                 m_state              = State::Closed;
        int                   m_failureCount       = 0;
        int                   m_halfOpenSuccesses  = 0;
        bool                  m_halfOpenInProgress = false;
        int                   m_failureThreshold   = 5;
        int                   m_successThreshold   = 1;
        uint32_t              m_resetTimeoutMs     = 30000;
        std::chrono::steady_clock::time_point m_openedAt;
    };
}
