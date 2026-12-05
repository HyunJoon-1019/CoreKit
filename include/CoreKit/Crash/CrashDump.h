#pragma once
#include "../IModule.h"
#include <string>

#ifndef _WIN32
#include <signal.h>
#else
#include <windows.h>
#endif

namespace CoreKit
{
    class COREKIT_API CrashDump : public IModule
    {
    public:
        Result<void> Init()     override;
        void Shutdown() override;

        // 수동 덤프 생성
        Result<void> CreateDump(const std::string& filePath = "");

        void SetDumpPath(const std::string& path);     // 덤프 저장 경로

    private:
#ifdef _WIN32
        static LONG WINAPI UnhandledExceptionHandler(EXCEPTION_POINTERS* pExceptionInfo);
        Result<void> WriteDump(const std::string& filePath, EXCEPTION_POINTERS* pExceptionInfo);
        std::string GenerateDumpPath();
#else
        static void PosixSignalHandler(int signum, siginfo_t* info, void* context);
        void WritePosixDump(const char* filePath, int signum);
#endif

        std::string m_dumpPath;
        char m_dumpPathSafe[512] = {};
    };
}
