#pragma once
#include "Utils/Result.h"

#if defined(_WIN32) || defined(__CYGWIN__)
    #ifdef COREKIT_EXPORTS
        #define COREKIT_API __declspec(dllexport)
    #else
        #define COREKIT_API __declspec(dllimport)
    #endif
#else
    #define COREKIT_API __attribute__((visibility("default")))
#endif

namespace CoreKit
{
    class COREKIT_API IModule
    {
    public:
        virtual ~IModule() = default;

        virtual Result<void> Init()     = 0;
        virtual void         Shutdown() = 0;

        bool IsEnabled() const { return m_enabled; }

    protected:
        bool m_enabled = false;
    };
}
