#pragma once

#include "CoreKit/CoreKitTypes.h"
#include <string>
#include <vector>
#include <memory>

namespace CoreKit
{
    struct COREKIT_API ProcessEntry
    {
        uint32_t    pid;
        std::string name;
        std::string exePath;
        double      cpuUsage;
        uint64_t    memoryBytes;
    };

    enum class ProcessPriority
    {
        Idle,
        BelowNormal,
        Normal,
        AboveNormal,
        High,
        RealTime
    };

    class COREKIT_API ProcessManager : public IModule
    {
    public:
        ProcessManager();
        virtual ~ProcessManager();

        virtual Result<void> Init() override;
        virtual void         Shutdown() override;

        // Retrieves a list of running processes.
        Result<std::vector<ProcessEntry>> Enumerate() const;

        // Forcefully terminates the specified process.
        Result<void> Terminate(uint32_t pid) const;

        // Suspends all threads of the specified process.
        Result<void> Suspend(uint32_t pid) const;

        // Resumes all suspended threads of the specified process.
        Result<void> Resume(uint32_t pid) const;

        // Sets the base scheduling priority of the specified process.
        Result<void> SetPriority(uint32_t pid, ProcessPriority priority) const;

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl; // Pimpl idiom for platform separation
    };
}
