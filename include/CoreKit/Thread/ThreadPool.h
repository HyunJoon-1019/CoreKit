#pragma once
#include "../IModule.h"
#include <functional>
#include <future>
#include <cstdint>

namespace CoreKit
{
    class COREKIT_API ThreadPool : public IModule
    {
    public:
        ThreadPool();
        ~ThreadPool();

        Result<void> Init()     override;
        void Shutdown() override;

        void SetThreadCount(uint32_t count); // 기본: CPU 코어 수

        // 작업 제출
        void Post(std::function<void()> task);

        // 결과 반환이 필요한 작업
        template<typename F, typename R = std::invoke_result_t<F>>
        std::future<R> Submit(F&& task)
        {
            auto promise = std::make_shared<std::promise<R>>();
            auto future  = promise->get_future();
            Post([promise, task = std::forward<F>(task)]() mutable {
                if constexpr (std::is_void_v<R>)
                {
                    try { task(); promise->set_value(); }
                    catch (...) { promise->set_exception(std::current_exception()); }
                }
                else
                {
                    try { promise->set_value(task()); }
                    catch (...) { promise->set_exception(std::current_exception()); }
                }
            });
            return future;
        }

        uint32_t GetThreadCount()  const;
        uint32_t GetPendingCount() const; // 대기 중인 작업 수

    private:
        void WorkerThread();

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
