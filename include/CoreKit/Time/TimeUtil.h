#pragma once
#include "../CoreKitTypes.h"

namespace CoreKit
{
    class COREKIT_API TimeUtil : public IModule
    {
    public:
        Result<void> Init()     override;
        void Shutdown() override;

        // Current local time formatted by strftime-style pattern
        static std::string NowFormatted (const std::string& format = "%Y-%m-%d %H:%M:%S");
        static std::string NowForLog    ();        // "2026-04-02 15:30:00.123"
        static std::string NowForFileName();       // "20260402_153000"

        // Unix timestamp conversion
        static std::string TimestampToString(uint64_t unixTimestamp,
                                             const std::string& format = "%Y-%m-%d %H:%M:%S");
        static uint64_t    StringToTimestamp(const std::string& timeStr,
                                             const std::string& format = "%Y-%m-%d %H:%M:%S");

        // High-precision elapsed time (not Unix epoch — use for intervals and log ordering)
        static uint64_t NowMilliseconds();
        static uint64_t NowMicroseconds();

        // Unix epoch time in milliseconds
        static uint64_t EpochMilliseconds();
    };
}
