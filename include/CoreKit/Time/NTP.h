#pragma once
#include "../CoreKitTypes.h"

namespace CoreKit
{
    class COREKIT_API NTP : public IModule
    {
    public:
        NTP();
        ~NTP();

        Result<void> Init()     override;
        void Shutdown() override;

        Result<void> Sync(); // Immediate synchronization

        void SetServer        (const std::string& host, int port = 123);
        void SetSyncIntervalMs(uint32_t ms);     // Periodic sync interval (0 = disabled)
        void SetOnSync        (NTPSyncCallback callback);
        void SetMaxOffsetMs   (int64_t maxMs);   // 받아들일 최대 오프셋 (ms), 기본: 3,600,000 (1시간)

        int64_t     GetOffsetMs    () const;
        bool        IsSynced       () const;
        std::string GetLastKissCode() const; // 최근 Kiss-of-Death 코드 ("DENY","RATE","RSTR", "" = 없음)

    private:
        Result<void> QueryNTP(int64_t& outOffsetMs);
        void SyncThread();

        std::mutex      m_mutex;                        // protects m_server, m_port, m_intervalMs, m_callback
        std::string     m_server     = "pool.ntp.org";
        int             m_port       = 123;
        uint32_t        m_intervalMs = 0;
        NTPSyncCallback m_callback;

        std::atomic<int64_t> m_offsetMs{ 0 };
        std::atomic<bool>    m_synced{ false };

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
