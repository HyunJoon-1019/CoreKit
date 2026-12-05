#pragma once
#include "../CoreKitTypes.h"

namespace CoreKit
{
    class COREKIT_API MemoryMonitor : public IModule
    {
    public:
        MemoryMonitor();
        ~MemoryMonitor();

        Result<void> Init()     override;
        void Shutdown() override;

        MemorySnapshot GetSnapshot() const;
        bool           IsMemoryLeaking(uint32_t checkWindowSeconds, uint64_t growthThresholdBytes) const;

        void SetCheckIntervalMs (uint32_t ms);
        void SetWarningThreshold(uint64_t bytes);
        void SetOnWarning       (MemoryWarningCallback callback);

    private:
        void MonitorThread();
        void Collect();       ///< 현재 프로세스 메모리 정보를 즉시 수집 (Init/MonitorThread 공유)

        std::mutex            m_settingsMutex;    // protects m_intervalMs, m_threshold, m_callback
        uint32_t              m_intervalMs = 5000;
        uint64_t              m_threshold  = 0;
        MemoryWarningCallback m_callback;

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
