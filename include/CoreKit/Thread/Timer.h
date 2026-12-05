#pragma once
#include "../CoreKitTypes.h"

namespace CoreKit
{
    class COREKIT_API Timer : public IModule
    {
    public:
        Timer();
        ~Timer();

        Result<void> Init()     override;
        void Shutdown() override;

        TimerID Schedule    (const std::string& name, uint32_t intervalMs,
                             TimerCallback callback);
        TimerID ScheduleOnce(const std::string& name, uint32_t delayMs,
                             TimerCallback callback);

        void Cancel   (TimerID id);
        void CancelAll();

    private:
        void TimerThread();

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
