#pragma once
#include "../CoreKitTypes.h"

namespace CoreKit
{
    class COREKIT_API ProcessInfo : public IModule
    {
    public:
        Result<void> Init()     override;
        void Shutdown() override;

        ProcessSnapshot GetSnapshot() const;

    private:
        uint64_t m_startTick = 0;
    };
}
