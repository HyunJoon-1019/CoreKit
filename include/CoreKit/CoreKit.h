#pragma once

#include "CoreKitTypes.h"

#include "Logging/Logger.h"
#include "Crash/CrashDump.h"
#include "Watchdog/Watchdog.h"
#include "Memory/MemoryMonitor.h"
#include "Memory/MemoryPool.h"
#include "Memory/SlabPool.h"
#include "System/SysInfo.h"
#include "System/ProcessInfo.h"
#include "System/ProcessManager.h"
#include "System/NetStat.h"
#include "Time/TimeUtil.h"
#include "Time/NTP.h"
#include "Config/Config.h"
#include "Thread/ThreadPool.h"
#include "Thread/Timer.h"
#include "Network/TCP/TCPServer.h"
#include "Network/TCP/TCPClient.h"
#include "Network/TCP/TCPSession.h"
#include "Network/UDP/UDPServer.h"
#include "Network/UDP/UDPClient.h"
#include "Network/FTPClient.h"
#include "Network/SFTPClient.h"
#include "Network/HTTPClient.h"
#include "Network/IPC/IPCServer.h"
#include "Network/IPC/IPCClient.h"
#include "Network/WSClient.h"
#include "Network/WSServer.h"
#include "Network/Mail/MailMessage.h"
#include "Network/Mail/SMTPClient.h"
#include "Network/Mail/SMTPServer.h"
#include "Network/Mail/POP3Server.h"
#include "Network/Mail/IMAPServer.h"
#include "Network/Mail/MailReader.h"
#include "Network/NAT/PortMapper.h"
#include "Network/NAT/STUN.h"
#include "Network/Discovery/mDNS.h"
#include "Network/Discovery/SSDP.h"
#include "Network/DDNS/DDNSUpdater.h"
#include "Network/ACME/ACMEClient.h"
#include "Network/HTTPServer.h"
#include "System/NetworkInfo.h"
#include "Utils/JsonUtil.h"
#include "Utils/CircuitBreaker.h"
#include "Utils/RateLimiter.h"
#include "Utils/Retry.h"
#include "Utils/EventBus.h"
#include "Metrics/MetricsCollector.h"
#include "Notify/NotificationManager.h"
#include "Notify/ToastNotification.h"
#include "Notify/TrayIcon.h"

#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

namespace CoreKit
{
    using ModuleFactory = std::function<std::unique_ptr<IModule>()>;

    class COREKIT_API CoreKit
    {
    public:
        static CoreKit& Instance();

        // Register a system module dynamically
        static void RegisterModule(const ModuleID& id, ModuleFactory factory, const std::vector<ModuleID>& dependencies = {});

        // Initialize with requested modules
        // Dependencies are resolved and auto-enabled automatically
        void Init    (std::initializer_list<ModuleID> modules);
        void Shutdown();

        // Runtime ON/OFF
        // Enabling a module also enables its dependencies automatically
        void Enable (ModuleID module);
        void Disable(ModuleID module);

        // Module status queries
        bool            IsEnabled  (ModuleID module) const;
        ModuleState     GetState   (ModuleID module) const;
        ModuleStateList GetAllStates()             const;

        // Single-instance module access ??returns nullptr if not enabled
        template<typename T>
        T* Get()
        {
            return static_cast<T*>(GetModuleInstanceRaw(typeid(T).name()));
        }

        // Multi-instance creation (Socket classes)
        // CoreKit owns the lifetime ??released on Shutdown()
        // Returns nullptr if Init() fails
        template<typename T>
        std::shared_ptr<T> Create()
        {
            auto instance = std::make_shared<T>();
            if (!instance->Init().IsOK())
                return nullptr;
            TrackMultiInstance(instance);
            return instance;
        }

    private:
        CoreKit();
        ~CoreKit();

        CoreKit(const CoreKit&)            = delete;
        CoreKit& operator=(const CoreKit&) = delete;

        IModule* GetModuleInstanceRaw(const char* typeName) const;
        void     TrackMultiInstance(std::shared_ptr<IModule> instance);

        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
