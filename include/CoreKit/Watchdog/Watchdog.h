#pragma once
#include "../CoreKitTypes.h"

namespace CoreKit
{
    class COREKIT_API Watchdog : public IModule
    {
    public:
        Watchdog();
        ~Watchdog();

        Result<void> Init()     override;
        void Shutdown() override;

        void RegisterThread  (const std::string& name, uint32_t timeoutMs = 5000);
        void UnregisterThread(const std::string& name);
        void Heartbeat       (const std::string& name);

        void SetOnTimeout(WatchdogCallback callback);

        /**
         * @brief 미등록 스레드 이름으로 Heartbeat()가 호출될 때 발화되는 콜백을 설정합니다.
         *
         * 타이핑 오류나 RegisterThread() 누락을 조기에 발견할 수 있습니다.
         * @param callback 인자로 미등록 이름이 전달됩니다. nullptr이면 감지 비활성화.
         */
        void SetOnUnregisteredHeartbeat(ErrorCallback callback);

    private:
        void MonitorThread();

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
