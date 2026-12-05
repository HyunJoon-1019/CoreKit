#pragma once
#include "../CoreKitTypes.h"

namespace CoreKit
{
    class COREKIT_API SysInfo : public IModule
    {
    public:
        Result<void> Init()     override;
        void Shutdown() override;

        const SystemInfo& Get()      const;
        std::string       ToString() const; // Formatted string for crash reports
        void              Refresh();

    private:
        void Collect();

        SystemInfo m_info;
    };
}
